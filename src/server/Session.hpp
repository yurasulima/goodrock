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
#include "Identity.hpp"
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

    struct BlockPos {
        int x, y, z;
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
        const Identity& identity() const {
            return identity_;
        }
        void setIdentity(Identity identity) {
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
        }  // коли клієнту не віримо
        const Look& look() const {
            return look_;
        }

        // що гравець зробив із минулого тіка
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
        std::vector<game::ItemStack> takeDropped() {
            return inventory_.takeDropped();
        }

        // інвентар
        const game::Inventory& inventory() const {
            return inventory_;
        }
        void returnCursor() {
            inventory_.returnCursor();
        }

        // кладе в інвентар, повертає, скільки не влізло
        int collect(std::int16_t id, int count) {
            return inventory_.add(id, count);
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
            const Messages* cached;
        };

        void send(const std::vector<std::byte>& data);
        void sendChunks(std::int32_t radius);
        void sendGameMode();

        void handlePacket(const RawPacket& raw);
        void handleLogin();
        void handleResourcePackResponse(protocol::BinaryReader& reader);
        void handleChunkRadiusRequest(protocol::BinaryReader& reader);
        void handleInputActions(protocol::BinaryReader& reader);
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
        Identity identity_;
        State state_ = State::LOGIN;
        bool spawned_ = false;
        protocol::Vec3 spawn_;  // де гравець з'явиться
        std::optional<protocol::Vec3> position_;
        Look look_;
        game::GameMode mode_ = game::GameMode::CREATIVE;
        game::Inventory inventory_;
        bool inventoryOpen_ = false;

        std::vector<BlockPos> breaks_;
        std::vector<protocol::BlockClick> clicks_;
        std::vector<protocol::BlockAction> blockActions_;
        std::vector<std::string> chat_;
        bool statusRequested_ = false;  // гравець написав /os

        ChunkCache* cache_ = nullptr;
        std::int32_t sentRadius_ = 0;
        std::vector<Queued> queued_;
        protocol::PacketBatch outgoing_;
    };
}  // namespace gc::server
