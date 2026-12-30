#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "protocol/BatchCodec.hpp"
#include "protocol/Constants.hpp"
#include "protocol/packets/LevelChunkPacket.hpp"
#include "server/ChunkEncoder.hpp"
#include "world/BlockStorage.hpp"

namespace gc::server {
    // готові до надсилання повідомлення
    using Messages = std::vector<std::vector<std::byte>>;

    // стиснуті чанки навколо (0, 0), однакові для всіх, хто з'являється там
    class ChunkCache {
    public:
        explicit ChunkCache(const world::BlockStorage& blocks) : blocks_{blocks} {}

        // тільки ігровий потік
        const Messages& get(std::int32_t radius) {
            auto& messages = cache_.at(static_cast<std::size_t>(radius));
            if (messages.empty()) {
                protocol::PacketBatch batch;
                for (int x = -radius; x <= radius; ++x) {
                    for (int z = -radius; z <= radius; ++z) {
                        const auto data = payload(x, z);
                        const protocol::LevelChunkPacket packet{x, z, data};
                        protocol::BinaryWriter writer;
                        packet.write(writer);
                        batch.add(std::to_underlying(packet.id()), writer.data());
                    }
                }
                messages = batch.take();
            }
            return messages;
        }

        void invalidate() {
            for (auto& messages : cache_) {
                messages.clear();
            }
        }
        // байтів ОЗП у готових повідомленнях
        std::size_t memory() const {
            std::size_t bytes = 0;
            for (const auto& messages : cache_) {
                for (const auto& message : messages) {
                    bytes += message.capacity();
                }
            }
            return bytes;
        }
        // байти одного чанка; незавантажений вважаємо плоским
        std::vector<std::uint8_t> payload(int cx, int cz) const {
            const auto* chunk = blocks_.chunk(cx, cz);
            return chunk ? encodeChunk(*chunk, cx, cz) : flatChunkPayload();
        }

    private:
        const world::BlockStorage& blocks_;
        std::array<Messages, protocol::CHUNK_RADIUS + 1> cache_;
    };
}  // namespace gc::server
