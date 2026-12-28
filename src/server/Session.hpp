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
#include "world/item/Items.hpp"
#include "ChunkCache.hpp"
#include "PlayerIdentity.hpp"
#include "game/Containers.hpp"
#include "game/Inventory.hpp"
#include "game/PlayerData.hpp"
#include "protocol/BatchCodec.hpp"
#include "protocol/Types.hpp"
#include "protocol/packets/InputActions.hpp"
#include "protocol/packets/InventoryTransactionPacket.hpp"
#include "protocol/packets/Packet.hpp"

namespace gc::server {
    struct RawPacket {
        protocol::PacketId id;
        std::vector<std::uint8_t> body;
    };

    using core::BlockPos;

    // слот скрині чи печі, який щойно змінив гравець
    struct ContainerChange {
        game::ContainerBlocks container;
        std::uint8_t slot;
    };

    // куди дивиться гравець, у градусах
    struct Look {
        float pitch = 0, yaw = 0, headYaw = 0;
    };

    // Один клієнт: розбирає його пакети й надсилає йому наші.
    // push, setSender, close та isClosed можна кликати з мережевих потоків, решту лише під замком Server.
    class Session {
    public:
        using Sender = std::function<void(const std::vector<std::byte>&)>;

        // з'єднання
        void push(std::vector<std::byte> batch);
        void setSender(Sender sender);
        void flush();  // надсилає все, що накопичилося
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
        const PlayerIdentity& identity() const {
            return identity_;
        }
        void setIdentity(PlayerIdentity identity) {
            identity_ = std::move(identity);
        }  // до addSession
        void setPlayer(const game::PlayerData& player);
        game::PlayerData player() const;  // що зберегти

        // стан
        void tick(ChunkCache& cache);  // обробляє пакети, що надійшли
        bool isInGame() const {
            return state_ == State::IN_GAME;
        }
        // клієнт уже попросив чанки, а ми їх ще не надіслали
        bool waitsForChunks() const {
            return state_ == State::SPAWNING && sentRadius_ > 0 && !spawned_;
        }
        bool isCreative() const {
            return mode_ == game::GameMode::CREATIVE;
        }
        bool isDead() const {
            return health_ == 0;
        }
        game::GameMode mode() const {
            return mode_;
        }
        int radius() const {
            return sentRadius_;
        }
        const protocol::Vec3& spawn() const {
            return spawn_;
        }
        // позиція ніг з останнього пакета клієнта
        const std::optional<protocol::Vec3>& position() const {
            return position_;
        }
        void setPosition(const protocol::Vec3& feet) {
            position_ = feet;
            moves_.clear();
        }  // коли клієнту не віримо
        const Look& look() const {
            return look_;
        }
        bool isSneaking() const {
            return sneaking_;
        }
        int health() const {
            return health_;
        }
        const game::Hunger& hunger() const {
            return hunger_;
        }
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
        std::vector<std::string> takeChat() {
            return std::exchange(chat_, {});
        }
        bool takeStatusRequest() {
            return std::exchange(statusRequested_, false);
        }
        bool takeRespawnRequest() {
            return std::exchange(respawnRequested_, false);
        }
        std::vector<ContainerChange> takeContainerChanges() {
            return std::exchange(containerChanges_, {});
        }
        std::vector<game::ItemStack> takeDropped() {
            return inventory_.takeDropped();
        }
        // інструмент у руці; nullptr: рука або не інструмент
        const world::Tool* heldTool() const {
            return world::items().toolOf(held().id);
        }
        // здоров'я
        void hurt(int damage);
        void heal(int amount);
        void tire(float points);  // рух і праця: у виживанні від них голоднішають
        void respawn(const protocol::Vec3& feet);  // повне здоров'я й телепорт

        // інвентар
        const game::Inventory& inventory() const {
            return inventory_;
        }
        void returnItems() {
            inventory_.returnItems();
        }
        void dropInventory() {
            inventory_.dropAll();
        }

        // кладе в інвентар, повертає, скільки не влізло
        int collect(std::int16_t id, int count, std::uint16_t damage) {
            return inventory_.add(id, count, damage);
        }
        // поставлений блок: у виживанні предмет витрачається
        void consume(int slot) {
            if (!isCreative()) {
                inventory_.remove(slot, 1);
            }
        }

        // стає в чергу, клієнту піде у flush
        void sendPacket(const protocol::OutboundPacket& packet);
        void sendSpawn();  // чанки навколо spawn() мають бути завантажені
        void sendCenter(int x, int y, int z);
        void sendChunk(int cx, int cz);
        void sendInventory();
        void openWindow(world::WindowType type, int x, int y, int z);  // вікно блока, що стоїть тут
        void openContainer(world::WindowType type, world::BlockStorage& blocks, const game::ContainerBlocks& container);
        void updateFurnace();  // шле, що змінилося у відкритій печі з минулого разу
        void closeContainer();             // закриває сервер: блок зламали або гравець далеко
        void sendContainerSlot(int slot);  // хтось інший змінив слот відкритого блока
        // яку скриню чи піч гравець зараз бачить
        std::optional<game::ContainerBlocks> container() const {
            return isDead() ? std::nullopt : container_;
        }
        // що гравець тримає в руці
        const game::ItemStack& held() const {
            return inventory_.at(heldSlot_);
        }
        // викопав блок: у виживанні інструмент зношується
        void wearHeld() {
            if (!isCreative()) {
                inventory_.wear(heldSlot_);
                sendInventory();
            }
        }
    private:
        enum class State {
            LOGIN,
            RESOURCE_PACKS,
            SPAWNING,
            IN_GAME,
        };
        int heldSlot_ = 0;  // вибраний швидкий слот, 0..8
        // батч перед кешованими чанками та самі чанки
        struct Queued {
            protocol::PacketBatch before;
            const Messages* cached;
        };

        // мертвий бачить світ і чат, але нічого не робить
        bool canAct() const {
            return isInGame() && !isDead();
        }

        void send(const std::vector<std::byte>& data);
        void sendChunks(std::int32_t radius);
        void sendGameMode();
        void sendHealth();
        void useItem();  // почав їсти або доїв
        void sendGrid();
        void sendContainer();
        std::vector<world::ItemStack*> containerSlots();  // порожньо, якщо нічого не відкрито
        void rememberSlot(int slot, const world::ItemStack& stack);  // клієнт уже знає, що тут у печі
        void forgetWindow();                       // вікно закрите: речі з курсора й сітки повертаються

        void handlePacket(const RawPacket& raw);
        void handleLogin();
        void handleResourcePackResponse(protocol::BinaryReader& reader);


        void handleChunkRadiusRequest(protocol::BinaryReader& reader);
        void handlePlayerInput(protocol::BinaryReader& reader);  // щотіка: де стоїть, куди дивиться, що копає
        void handleText(protocol::BinaryReader& reader);
        void handlePlayerAction(protocol::BinaryReader& reader);
        void handleInventoryTransaction(protocol::BinaryReader& reader);
        void handleMobEquipment(protocol::BinaryReader& reader);
        void handleRespawn(protocol::BinaryReader& reader);
        void handleViolationWarning(protocol::BinaryReader& reader);

        void handleInputActions(protocol::BinaryReader& reader);
        void acceptPosition(const protocol::Vec3& feet);
        void handleStackRequests(std::span<const protocol::StackRequest> requests);
        void handleInteract(protocol::BinaryReader& reader);
        void handleContainerClose(protocol::BinaryReader& reader);
        void handleCommand(std::string_view line);

        // спільне з мережевими потоками
        std::atomic<bool> closed_{false};
        std::mutex mutex_;
        Sender sender_;                    // під mutex_
        std::vector<RawPacket> incoming_;  // під mutex_

        // решту захищає замок Server
        PlayerIdentity identity_;
        State state_ = State::LOGIN;
        bool spawned_ = false;
        protocol::Vec3 spawn_;  // де гравець з'явиться
        std::optional<protocol::Vec3> position_;
        int staleMoves_ = 0;  // скільки ще пакетів зі старим місцем пробачимо після телепорту
        Look look_;
        bool sneaking_ = false;
        game::GameMode mode_ = game::GameMode::CREATIVE;
        int health_ = game::MAX_HEALTH;
        game::Hunger hunger_;
        bool sprinting_ = false;
        std::uint64_t ticks_ = 0;
        std::optional<std::uint64_t> eatingSince_;  // тік, коли почав їсти
        game::Inventory inventory_;
        bool inventoryOpen_ = false;
        world::WindowType windowType_{};
        world::Furnace shownFurnace_;  // що клієнт уже знає про відкриту піч
        std::uint8_t window_ = 0;             // номер останнього вікна
        std::optional<game::ContainerBlocks> container_;  // відкрита скриня чи піч
        world::BlockStorage* blocks_ = nullptr;  // світ, де вона стоїть

        std::vector<protocol::Vec3> moves_;  // усі позиції за тік: пакети приходять пачками
        std::vector<BlockPos> breaks_;
        std::vector<ContainerChange> containerChanges_;
        std::vector<protocol::BlockClick> clicks_;
        std::vector<protocol::BlockAction> blockActions_;
        std::vector<std::string> chat_;
        bool statusRequested_ = false;  // гравець написав /os
        bool respawnRequested_ = false;

        ChunkCache* cache_ = nullptr;
        std::int32_t sentRadius_ = 0;
        std::vector<Queued> queued_;
        protocol::PacketBatch outgoing_;
    };
}  // namespace gc::server
