#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <mutex>
#include <span>
#include <vector>
#include <optional>
#include "ChunkCache.hpp"
#include "protocol/BatchCodec.hpp"
#include "protocol/packets/InventoryTransactionPacket.hpp"
#include "protocol/Types.hpp"
#include "protocol/packets/Packet.hpp"
#include <utility>
#include <string>
#include "Identity.hpp"
#include "game/Inventory.hpp"
#include "game/PlayerData.hpp"
#include <string_view>

#include "protocol/packets/InputActions.hpp"

namespace gc::server {
    struct RawPacket {
        protocol::PacketId id;
        std::vector<std::uint8_t> body;
    };

    struct BlockPos {
        int x, y, z;
    };
    struct Look { float pitch = 0, yaw = 0, headYaw = 0; };

    class Session {
    public:
        const Identity& identity() const { return identity_; }
        void setIdentity(Identity identity) { identity_ = std::move(identity); }  // до addSession
        std::vector<BlockPos> takeBreaks() { return std::exchange(breaks_, {}); }

        std::vector<protocol::BlockClick> takeClicks() { return std::exchange(clicks_, {}); }
        std::vector<protocol::BlockAction> takeBlockActions() { return std::exchange(blockActions_, {}); }
        // позиція ніг з останнього пакета клієнта
        const std::optional<protocol::Vec3> &position() const {
            return position_;
        }
        void setPosition(const protocol::Vec3& feet) { position_ = feet; }  // коли клієнту не віримо
        const Look& look() const { return look_; }
        std::vector<std::string> takeChat() { return std::exchange(chat_, {}); }

        void push(std::vector<std::byte> batch); // мережевий потік
        void tick(ChunkCache &cache); // ігровий потік
        using Sender = std::function<void(const std::vector<std::byte> &)>;

        void setPlayer(const game::PlayerData& player);
        game::PlayerData player() const;  // що зберегти
        const protocol::Vec3& spawn() const { return spawn_; }
        // клієнт уже попросив чанки, а ми їх ще не надіслали
        bool waitsForChunks() const { return state_ == State::SPAWNING && sentRadius_ > 0 && !spawned_; }
        void sendSpawn();  // чанки навколо spawn() мають бути завантажені

        void setSender(Sender sender);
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

        void sendPacket(const protocol::OutboundPacket &packet);

        void flush();

        bool isInGame() const {
            return state_ == State::IN_GAME;
        }

        int radius() const { return sentRadius_; }

        void sendCenter(int x, int y, int z);

        void sendChunk(int cx, int cz);
        const game::Inventory& inventory() const { return inventory_; }
        std::vector<game::ItemStack> takeDropped() { return inventory_.takeDropped(); }
        // кладе в інвентар, повертає, скільки не влізло
        int collect(std::int16_t id, int count) { return inventory_.add(id, count); }
        void sendInventory();

        bool isCreative() const { return mode_ == game::GameMode::CREATIVE; }
        // поставлений блок: у виживанні предмет витрачається
        void consume(int slot) {
            if (!isCreative()) {
                inventory_.remove(slot, 1);
            }
        }

    private:
        void sendGameMode();
        void handleCommand(std::string_view line);
        game::GameMode mode_ = game::GameMode::CREATIVE;
        Identity identity_;
        void handleInteract(protocol::BinaryReader &reader);
        void handleContainerClose(protocol::BinaryReader &reader);

        void handleStackRequests(std::span<const protocol::StackRequest> requests);
        void handleInputActions(protocol::BinaryReader &reader);
        std::vector<protocol::BlockAction> blockActions_;

        game::Inventory inventory_;  // тільки ігровий потік
        bool inventoryOpen_ = false;
        protocol::Vec3 spawn_;  // де гравець з'явиться
        bool spawned_ = false;
        void send(const std::vector<std::byte> &data);
        Look look_;
        void handlePacket(const RawPacket &packet); // замість handleBatch
        void sendChunks(std::int32_t radius);
        enum class State {
            LOGIN,
            RESOURCE_PACKS,
            SPAWNING,
            IN_GAME,
        };

        std::vector<BlockPos> breaks_;
        std::vector<protocol::BlockClick> clicks_;
        std::vector<std::string> chat_;  // тільки ігровий потік
        std::optional<protocol::Vec3> position_; // тільки ігровий потік
        State state_ = State::LOGIN; // чіпає тільки ігровий потік, замок не потрібен
        void handleChunkRadiusRequest(protocol::BinaryReader &reader);

        void handleLogin();

        void handleResourcePackResponse(protocol::BinaryReader &packet);

        std::int32_t sentRadius_ = 0; // тільки ігровий потік
        std::atomic<bool> closed_{false};
        Sender sender_;
        protocol::PacketBatch outgoing_; // тільки ігровий потік
        std::mutex mutex_;

        // батч перед кешованими чанками та самі чанки
        struct Queued {
            protocol::PacketBatch before;
            const Messages *cached;
        };

        std::vector<Queued> queued_;
        ChunkCache *cache_ = nullptr;
        std::vector<RawPacket> incoming_; // під mutex_
    };
} // namespace gc::server
