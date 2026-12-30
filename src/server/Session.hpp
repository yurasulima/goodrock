#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <mutex>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include "ChunkCache.hpp"
#include "PlayerIdentity.hpp"
#include "game/Containers.hpp"
#include "protocol/BatchCodec.hpp"
#include "protocol/Types.hpp"
#include "protocol/packets/InputActions.hpp"
#include "protocol/packets/InventoryTransactionPacket.hpp"
#include "protocol/packets/Packet.hpp"
#include "game/Player.hpp"
#include "game/WorldTime.hpp"


namespace gc::server {
    struct RawPacket {
        protocol::PacketId id;
        std::vector<std::uint8_t> body;
    };

    using core::BlockPos;

    struct ContainerChange {
        game::ContainerBlocks container;
        std::uint8_t slot;
    };


    // сторінка команди /os
    enum class StatusPage { SUMMARY, MEMORY, CHUNKS, THREADS };

    // Один клієнт: розбирає його пакети й надсилає йому наші.
    // push, setSender, close та isClosed можна кликати з мережевих потоків, решту лише під замком Server.
    class Session {
    public:
        using Sender = std::function<void(const std::vector<std::byte> &)>;

        // з'єднання
        void push(std::vector<std::byte> batch);

        void setSender(Sender sender);

        void flush();
        void kick(int reason, std::string_view message);

        void close() {
            closed_ = true;
        }

        bool isClosed() const {
            return closed_;
        }

        bool hasOutgoing() const {
            return !outgoing_.empty() || !queued_.empty();
        }

        // хто це і що про нього зберігаємо
        const PlayerIdentity &identity() const {
            return identity_;
        }

        void setIdentity(PlayerIdentity identity) {
            identity_ = std::move(identity);
        }

        void refuse() {
            refused_ = true;
        }
        void setPlayer(const game::PlayerData& data);
        game::PlayerData savedPlayer() const;
        game::Player& player() {
            return player_;
        }
        const game::Player& player() const {
            return player_;
        }

        // котра година у світі: піде клієнту під час входу
        void setWorldTime(std::int64_t time) {
            worldTime_ = time;
        }

        // стан
        void tick(ChunkCache &cache); // обробляє пакети, що надійшли
        bool isInGame() const {
            return state_ == State::IN_GAME;
        }

        bool waitsForChunks() const {
            return state_ == State::SPAWNING && sentRadius_ > 0 && !spawned_;
        }


        int radius() const {
            return sentRadius_;
        }

        const protocol::Vec3 &spawn() const {
            return spawn_;
        }

        // позиція ніг з останнього пакета клієнта
        const std::optional<protocol::Vec3> &position() const {
            return position_;
        }

        void setPosition(const protocol::Vec3 &feet) {
            position_ = feet;
            moves_.clear();
        } // коли клієнту не віримо


        // що гравець зробив із минулого тіка
        std::vector<protocol::Vec3> takeMoves() {
            return std::exchange(moves_, {});
        }

        std::vector<BlockPos> takeBreaks() {
            return std::exchange(breaks_, {});
        }

        std::vector<protocol::BlockClick> takeClicks() {
            return std::exchange(clicks_, {});
        }

        std::vector<protocol::BlockAction> takeBlockActions() {
            return std::exchange(blockActions_, {});
        }
        // кого гравець ударив, runtime id
        std::vector<std::uint64_t> takeAttacks() {
            return std::exchange(attacks_, {});
        }
        std::vector<std::string> takeChat() {
            return std::exchange(chat_, {});
        }

        // команди, яких не знає ядро, без "/"
        std::vector<std::string> takeCommands() {
            return std::exchange(commands_, {});
        }

        // чи натиснув гравець праву кнопку з предметом у руці, не цілячись у блок, з яким щось робиться
        bool takeAirClick() {
            return std::exchange(clickedAir_, false);
        }

        std::vector<std::int64_t> takeMapRequests() {
            return std::exchange(mapRequests_, {});
        }

        std::optional<StatusPage> takeStatusRequest() {
            return std::exchange(statusRequest_, std::nullopt);
        }

        std::optional<game::TimeChange> takeTimeChange() {
            return std::exchange(timeChange_, std::nullopt);
        }

        bool takeRespawnRequest() {
            return std::exchange(respawnRequested_, false);
        }

        std::vector<ContainerChange> takeContainerChanges() {
            return std::exchange(containerChanges_, {});
        }


        void respawn(const protocol::Vec3 &feet); // повне здоров'я й телепорт


        // стає в чергу, клієнту піде у flush
        void sendPacket(const protocol::OutboundPacket &packet);

        void sendSpawn(); // чанки навколо spawn() мають бути завантажені
        void sendCenter(int x, int y, int z);

        void sendChunk(int cx, int cz);

        void sendInventory();
        void showHealth();  // шле здоров'я й голод, якщо клієнт бачить не те
        void openWindow(world::WindowType type, int x, int y, int z); // вікно блока, що стоїть тут
        void openContainer(world::WindowType type, world::BlockStorage &blocks, const game::ContainerBlocks &container);

        void updateFurnace(); // шле, що змінилося у відкритій печі з минулого разу
        void closeContainer(); // закриває сервер: блок зламали або гравець далеко
        void sendContainerSlot(int slot); // хтось інший змінив слот відкритого блока
        // яку скриню чи піч гравець зараз бачить
        std::optional<game::ContainerBlocks> container() const {
            return player_.isDead() ? std::nullopt : container_;
        }

    private:
        enum class State {
            LOGIN,
            RESOURCE_PACKS,
            SPAWNING,
            IN_GAME,
        };

        // батч перед кешованими чанками та самі чанки
        struct Queued {
            protocol::PacketBatch before;
            const Messages *cached;
        };

        // мертвий бачить світ і чат, але нічого не робить
        bool canAct() const {
            return isInGame() && !player_.isDead();
        }

        void send(const std::vector<std::byte> &data);

        void sendChunks(std::int32_t radius);

        void sendGameMode();

        void sendHealth();
        void sendGrid();

        void sendContainer();

        std::vector<const world::ItemStack *> containerSlots() const; // порожньо, якщо нічого не відкрито
        std::vector<world::ItemStack *> editContainerSlots(); // те саме для зміни: чанк потрапить у збереження
        void rememberSlot(int slot, const world::ItemStack &stack); // клієнт уже знає, що тут у печі
        void forgetWindow(); // вікно закрите: речі з курсора й сітки повертаються

        void handlePacket(const RawPacket &raw);

        void handleLogin();

        void handleResourcePackResponse(protocol::BinaryReader &reader);


        void handleChunkRadiusRequest(protocol::BinaryReader &reader);

        void handlePlayerInput(protocol::BinaryReader &reader); // щотіка: де стоїть, куди дивиться, що копає
        void handleText(protocol::BinaryReader &reader);

        void handlePlayerAction(protocol::BinaryReader &reader);

        void handleInventoryTransaction(protocol::BinaryReader &reader);

        void handleMobEquipment(protocol::BinaryReader &reader);

        void handleRespawn(protocol::BinaryReader &reader);

        void handleViolationWarning(protocol::BinaryReader &reader);

        void handleInputActions(protocol::BinaryReader &reader);

        void acceptPosition(const protocol::Vec3 &feet);

        void handleStackRequests(std::span<const protocol::StackRequest> requests);

        void handleInteract(protocol::BinaryReader &reader);

        void handleContainerClose(protocol::BinaryReader &reader);

        void handleCommand(std::string_view line);

        // спільне з мережевими потоками
        std::atomic<bool> closed_{false};
        std::mutex mutex_;
        Sender sender_; // під mutex_
        std::vector<RawPacket> incoming_; // під mutex_

        // решту захищає замок Server
        PlayerIdentity identity_;
        State state_ = State::LOGIN;
        bool refused_ = false;
        bool spawned_ = false;
        protocol::Vec3 spawn_;
        std::int64_t worldTime_ = 0;
        std::optional<protocol::Vec3> position_;
        int staleMoves_ = 0; // скільки ще пакетів зі старим місцем пробачимо після телепорту

        game::Player player_;
        int shownHealth_ = 0;  // що клієнт уже знає
        int shownFood_ = 0;
        std::uint64_t ticks_ = 0;
        bool inventoryOpen_ = false;
        world::WindowType windowType_{};
        world::Furnace shownFurnace_; // що клієнт уже знає про відкриту піч
        std::uint8_t window_ = 0; // номер останнього вікна
        std::optional<game::ContainerBlocks> container_; // відкрита скриня чи піч
        world::BlockStorage *blocks_ = nullptr; // світ, де вона стоїть

        std::vector<protocol::Vec3> moves_; // усі позиції за тік: пакети приходять пачками
        std::vector<BlockPos> breaks_;
        std::vector<ContainerChange> containerChanges_;
        std::vector<protocol::BlockClick> clicks_;
        std::vector<protocol::BlockAction> blockActions_;
        std::vector<std::uint64_t> attacks_;
        std::vector<std::string> chat_;
        std::vector<std::string> commands_;
        std::vector<std::int64_t> mapRequests_;
        bool clickedAir_ = false;
        std::optional<StatusPage> statusRequest_; // гравець написав /os
        std::optional<game::TimeChange> timeChange_; // гравець написав /time
        bool respawnRequested_ = false;

        ChunkCache *cache_ = nullptr;
        std::int32_t sentRadius_ = 0;
        std::vector<Queued> queued_;
        protocol::PacketBatch outgoing_;
    };
} // namespace gc::server
