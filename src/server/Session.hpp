#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <mutex>
#include <span>
#include <vector>

#include "ChunkCache.hpp"
#include "protocol/BatchCodec.hpp"
#include "protocol/BinaryStream.hpp"
#include "protocol/packets/Packet.hpp"

namespace gc::server {
    struct RawPacket {
        protocol::PacketId id;
        std::vector<std::uint8_t> body;
    };



    class Session {
    public:
        void push(std::vector<std::byte> batch);  // мережевий потік
        void tick(ChunkCache& cache);             // ігровий потік
        using Sender = std::function<void(const std::vector<std::byte>&)>;
        void setSender(Sender sender);
        void close() {
            closed_ = true;
        }
        bool isClosed() const {
            return closed_;
        }
        bool hasOutgoing() const {
            return !outgoing_.empty() || !queued_.empty();
        }
        void flush();
        bool isInGame() const {
            return state_ == State::IN_GAME;
        }
    private:
        void send(const std::vector<std::byte>& data);
        void handlePacket(const RawPacket& packet);  // замість handleBatch
        void sendPacket(const protocol::OutboundPacket& packet);
        void sendChunks(std::int32_t radius);

        enum class State {
            LOGIN,
            RESOURCE_PACKS,
            SPAWNING,
            IN_GAME,
        };

        State state_ = State::LOGIN;  // чіпає тільки ігровий потік, замок не потрібен
        void handleChunkRadiusRequest(protocol::BinaryReader& reader);
        void handleLogin();
        void handleResourcePackResponse(protocol::BinaryReader& packet);
        std::int32_t sentRadius_ = 0;  // тільки ігровий потік
        std::atomic<bool> closed_{false};
        Sender sender_;
        protocol::PacketBatch outgoing_; // тільки ігровий потік
        std::mutex mutex_;
        // батч перед кешованими чанками та самі чанки
        struct Queued {
            protocol::PacketBatch before;
            const Messages* cached;
        };
        std::vector<Queued> queued_;
        ChunkCache* cache_ = nullptr;
        std::vector<RawPacket> incoming_;  // під mutex_
    };

}  // namespace gc::server
