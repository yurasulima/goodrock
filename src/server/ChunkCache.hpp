#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "protocol/BatchCodec.hpp"
#include "protocol/Constants.hpp"
#include "protocol/packets/LevelChunkPacket.hpp"
#include "world/FlatGenerator.hpp"

namespace gc::server {
    using Messages = std::vector<std::vector<std::byte>>;

    class ChunkCache {
    public:
        // тільки ігровий потік
        const Messages& get(std::int32_t radius) {
            auto& messages = cache_.at(static_cast<std::size_t>(radius));
            if (messages.empty()) {
                protocol::PacketBatch batch;
                const auto& payload = world::flatChunkPayload();
                for (int x = -radius; x <= radius; ++x) {
                    for (int z = -radius; z <= radius; ++z) {
                        const protocol::LevelChunkPacket packet{x, z, payload};
                        protocol::BinaryWriter writer;
                        packet.write(writer);
                        batch.add(std::to_underlying(packet.id()), writer.data());
                    }
                }
                messages = batch.take();
            }
            return messages;
        }


    private:

        std::array<Messages, protocol::CHUNK_RADIUS + 1> cache_;
    };
}  // namespace gc::server
