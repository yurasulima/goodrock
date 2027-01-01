#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <stop_token>
#include <string>
#include <taskflow/algorithm/for_each.hpp>
#include <taskflow/taskflow.hpp>
#include <limits>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>
#include "LevelStore.hpp"
#include "MapStore.hpp"
#include "NamedWorkers.hpp"
#include "PlayerStore.hpp"
#include "Replication.hpp"
#include "Session.hpp"
#include "TickStats.hpp"
#include "command/CommandRegistry.hpp"
#include "core/Process.hpp"
#include "core/Threads.hpp"
#include "game/MovementLimit.hpp"
#include "game/World.hpp"
#include "mod/ModHost.hpp"
#include "protocol/packets/HealthPackets.hpp"
#include "storage/MemoryStore.hpp"
#include "world/ChunkLoader.hpp"
#include "world/ChunkSaver.hpp"

namespace gc::server {
    // усе, що сервер пам'ятає про гравця, який уже в грі
    enum class DeathCause { FALL, OUT_OF_WORLD, ZOMBIE };
    struct PlayerLink {
        entt::entity entity;
        std::string name;

        int chunkX = 0;  // чанк, навколо якого клієнт має чанки
        int chunkZ = 0;
        int radius = protocol::CHUNK_RADIUS;      // радіус чанків, які клієнт має
        std::vector<std::pair<int, int>> wanted;  // ще не надіслані чанки

        std::unordered_map<std::uint64_t, std::uint64_t> known;     // id сутності -> тік, коли бачили востаннє
        std::unordered_set<std::uint64_t> knownPlayers;             // id гравців, яких клієнт бачить
        std::unordered_map<std::uint64_t, SentWaypoint> waypoints;  // позначки, які клієнт має на локатор-барі

        game::MovementLimit limit;
        std::uint64_t nextCorrection = 0;  // тік, з якого знову можна повертати гравця
        std::optional<game::ContainerBlocks> container;  // скриня, кришку якої він тримає відкритою

        std::unordered_set<std::int64_t> maps;  // номери мап, картинки яких просив клієнт

        std::uint64_t hurtAt = 0;
        std::uint64_t diedAt = 0;
        std::uint64_t respawnedAt = 0;
        std::uint64_t respawnAsked = 0;  // тік, коли натиснув «Відродитися»; 0: не чекає
        std::optional<BlockPos> bed;  // узголів'я ліжка, у якому зараз спить
        std::uint64_t asleepAt = 0;   // тік, коли ліг
    };

    class Server {
    public:
        // без аргументу світ живе лише в пам'яті
        explicit Server(std::shared_ptr<storage::KeyValueStore> store = std::make_shared<storage::MemoryStore>(),
                        std::shared_ptr<const world::Generator> generator = world::makeGenerator("hills", 111),
                        std::uint32_t randomSeed = 1);

        void start();
        void stop();  // чекає кінця тіка й дописує все на диск
        void tick();

        bool crashed() const {  // після stop(): чи зупинилися ми через помилку в тіку
            return crashed_;
        }
        std::size_t playerCount();  // з будь-якого потоку

        void addSession(std::shared_ptr<Session> session);
        void addMod(mod::LoadedMod mod);  // до start()
        void setMaxPlayers(std::size_t count) {  // до start()
            maxPlayers_ = count;
        }
        void setAnyPortalShape(bool allowed) {  // до start()
            world_.setAnyPortalShape(allowed);
        }
        std::size_t maxPlayers() const {
            return maxPlayers_;
        }
        void spawnMobs(int count) {
            world_.spawnMobs(count);
        }
        void hurtPlayers();  // удари мобів
        void changeTime(const command::Source& source, const game::TimeChange& change);

    private:
        void run(std::stop_token token);

        // вхід і збереження гравців
        bool loadSpawn(const Session& session);  // true, коли всі чанки навколо точки появи вже в пам'яті
        void savePlayer(const Session& session);

        // рух і чанки
        void movePlayer(Session& session, PlayerLink& link);
        void streamChunks(Session& session, PlayerLink& link, const protocol::Vec3& position);
        void sendReady(Session& session, PlayerLink& link);
        void unloadChunks();

        // здоров'я
        void updateHealth(Session& session, PlayerLink& link);
        void killPlayer(Session& session, PlayerLink& link, DeathCause cause);
        void respawnPlayer(Session& session, PlayerLink& link);
        void sendActorEvent(Session& session, const PlayerLink& link, protocol::ActorEventPacket::Event event);

        // сон, усе це у Sleep.cpp
        void goToBed(Session& session, const BlockPos& at);    // клацнув по ліжку
        void updateSleep(Session& session, PlayerLink& link);  // чи не час вставати
        void skipNight();                                      // настає ранок, якщо сплять усі
        void showSleep(Session& session, const PlayerLink& link);
        // порожньо, поки вантажиться чанк із ліжком
        std::optional<core::Vec3> respawnPoint(Session& session, const PlayerLink& link);

        // блоки
        void breakBlocks(Session& session);
        void useBlocks(Session& session);
        void useBlock(Session& session, const protocol::BlockClick& click);  // правила у game/BlockUse
        void openWindow(Session& session, const BlockPos& at);
        void shareContainer(Session& session);                    // показує зміни в скрині решті глядачів
        void watchContainer(Session& session, PlayerLink& link);  // стежить, хто відкрив і хто закрив
        void moveLid(const game::ContainerBlocks& container, bool open);
        void digBlocks(Session& session);
        void startDigging(Session& session, const protocol::BlockAction& target);
        void stopDigging(Session& session);
        void finishDigging(Session& session, const protocol::BlockAction& target);
        void sendBlockChanges();
        // бій
        void attackMobs(Session& session, const PlayerLink& link);
        void sendMobEvents();
        // предмети
        void dropItems(Session& session, const PlayerLink& link);
        void pickUpItems(Session& session, PlayerLink& link);

        // повідомлення й ефекти
        void relayChat(Session& session, const PlayerLink& link);
        void runCommands(Session& session, const PlayerLink& link);  // спершу команди ядра, потім модів
        void useMap(Session& session, const PlayerLink& link);       // розгортає порожню мапу й малює ту, що в руці
        void sendMaps();                                             // картинки мап: кому треба і що змінилося
        void announce(const std::string& message);
        void sendTime();
        // відповідь на /os, усе це у Status.cpp
        void sendStatus(Session& session, StatusPage page) const;
        std::string summaryText() const;
        std::string memoryText() const;
        std::string chunksText() const;
        std::string threadsText() const;
        void sendNearby(int x, int z, const protocol::OutboundPacket& packet, const Session* except = nullptr);
        // Показує гравцям поруч, що щойно зробили правила гри. breaker: хто зламав блок і вже сам
        // намалював частинки
        void sendEvents(const Session* breaker = nullptr);
        void sendBlock(Session& session, const BlockPos& at) const;  // що тут стоїть насправді

        std::mutex mutex_;
        std::vector<std::shared_ptr<Session>> sessions_;
        std::unordered_map<Session*, PlayerLink> players_;  // лише ті, хто вже в грі
        std::size_t maxPlayers_ = std::numeric_limits<std::size_t>::max();
        std::uint64_t tickCount_ = 0;
        bool blocksChanged_ = false;
        bool crashed_ = false;
        TickStats tickStats_;
        command::CommandRegistry commands_;
        core::CpuMeter cpu_;
        core::ThreadMeter threads_;
        std::shared_ptr<storage::KeyValueStore> store_;
        std::chrono::steady_clock::time_point startedAt_ = std::chrono::steady_clock::now();

        // Далі порядок важливий: поля створюються згори вниз, а знищуються знизу вгору.
        // source_ потрібен loader_ і world_, world_ потрібен chunkCache_,
        // а background_ має дочекатися своїх задач, поки loader_ ще живий.
        world::ChunkSource source_;
        core::Vec3 spawn_;  // ноги гравця, що з'являється вперше або після смерті
        world::ChunkLoader loader_{source_};
        world::ChunkSaver saver_;
        PlayerStore playerStore_;
        LevelStore levelStore_;
        MapStore mapStore_;
        // паралельна робота всередині тіка
        tf::Executor executor_{std::thread::hardware_concurrency(), std::make_shared<NamedWorkers>("parallel", true)};
        // чанки й запис на диск
        tf::Executor background_{2, std::make_shared<NamedWorkers>("background")};
        game::World world_;
        ChunkCache chunkCache_{world_.blocks()};
        mod::ModHost mods_{world_, [this](const std::string& text) { announce(text); }};
        std::jthread thread_;  // останнім: знищується першим і чекає потік, поки решта полів ще жива
    };
}  // namespace gc::server
