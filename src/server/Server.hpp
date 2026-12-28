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
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>
#include "PlayerStore.hpp"
#include "Replication.hpp"
#include "Session.hpp"
#include "TickStats.hpp"
#include "core/Process.hpp"
#include "game/Digging.hpp"
#include "game/FallDamage.hpp"
#include "game/MovementLimit.hpp"
#include "game/World.hpp"
#include "mod/ModHost.hpp"
#include "protocol/packets/HealthPackets.hpp"
#include "storage/MemoryStore.hpp"
#include "world/ChunkLoader.hpp"
#include "world/ChunkSaver.hpp"

namespace gc::server {
    // усе, що сервер пам'ятає про гравця, який уже в грі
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
        std::optional<game::Digging> digging;
        std::optional<game::ContainerBlocks> container;  // скриня, кришку якої він тримає відкритою

        game::FallTracker fall;
        std::uint64_t hurtAt = 0;
        std::uint64_t diedAt = 0;
        std::uint64_t respawnedAt = 0;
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
        void spawnMobs(int count) {
            world_.spawnMobs(count);
        }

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
        void killPlayer(Session& session, PlayerLink& link, bool inVoid);
        void respawnPlayer(Session& session, PlayerLink& link);
        void sendActorEvent(Session& session, const PlayerLink& link, protocol::ActorEventPacket::Event event);

        // блоки
        void breakBlocks(Session& session);
        void useBlocks(Session& session);  // кліки: відкрити блок або поставити новий
        bool openBlock(Session& session, const protocol::BlockClick& click);
        void shareContainer(Session& session);                    // показує зміни в скрині решті глядачів
        void watchContainer(Session& session, PlayerLink& link);  // стежить, хто відкрив і хто закрив
        void moveLid(const game::ContainerBlocks& container, bool open);
        void placeBlock(Session& session, const protocol::BlockClick& click);
        bool stripBlock(Session& session, const protocol::BlockClick& click);
        bool makePath(Session& session, const protocol::BlockClick& click);  // лопатою по землі
        bool tillBlock(Session& session, const protocol::BlockClick& click);  // мотикою по землі
        bool plantSeeds(Session& session, const protocol::BlockClick& click);  // насінням по грядці
        void changeBlock(Session& session, const protocol::BlockClick& click, std::int32_t block);
        void digBlocks(Session& session, PlayerLink& link);
        void startDigging(const Session& session, PlayerLink& link, const protocol::BlockAction& target);
        void stopDigging(PlayerLink& link);
        void finishDigging(Session& session, PlayerLink& link, const protocol::BlockAction& target);
        // Прибирає блок разом із другою половиною дверей і дверима, що на ньому стояли.
        // except: кому не слати частинки; false, якщо тут немає світу
        bool removeBlock(int x, int y, int z, const Session* except = nullptr);
        void spawnItem(int x, int y, int z, const world::ItemStack& stack);  // предмет вискакує з блока
        void dropLoot(int x, int y, int z, std::int32_t block, const world::Tool* tool = nullptr);
        void sendBlockChanges();

        // предмети
        void dropItems(Session& session, const PlayerLink& link);
        void pickUpItems(Session& session, PlayerLink& link);

        // повідомлення й ефекти
        void relayChat(Session& session, const PlayerLink& link);
        void announce(const std::string& message);
        void sendStatus(Session& session) const;  // відповідь на /os
        void sendNearby(int x, int z, const protocol::OutboundPacket& packet, const Session* except = nullptr);

        std::mutex mutex_;
        std::vector<std::shared_ptr<Session>> sessions_;
        std::unordered_map<Session*, PlayerLink> players_;  // лише ті, хто вже в грі
        std::uint64_t tickCount_ = 0;
        bool blocksChanged_ = false;
        bool crashed_ = false;
        TickStats tickStats_;
        core::CpuMeter cpu_;
        std::chrono::steady_clock::time_point startedAt_ = std::chrono::steady_clock::now();

        // Далі порядок важливий: поля створюються згори вниз, а знищуються знизу вгору.
        // source_ потрібен loader_ і world_, world_ потрібен chunkCache_,
        // а background_ має дочекатися своїх задач, поки loader_ ще живий.
        world::ChunkSource source_;
        core::Vec3 spawn_;  // ноги гравця, що з'являється вперше або після смерті
        world::ChunkLoader loader_{source_};
        world::ChunkSaver saver_;
        PlayerStore playerStore_;
        tf::Executor executor_;       // паралельна робота всередині тіка
        tf::Executor background_{2};  // чанки й запис на диск
        game::World world_;
        ChunkCache chunkCache_{world_.blocks()};
        mod::ModHost mods_{world_.blocks(), [this](const std::string& text) { announce(text); }};
        std::jthread thread_;  // останнім: знищується першим і чекає потік, поки решта полів ще жива
    };
}  // namespace gc::server
