#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include "protocol/packets/BlockActorDataPacket.hpp"
#include "world/Chunk.hpp"

namespace gc::server {
    // де друга половина скрині, що стоїть на x z; порожньо, якщо скриня звичайна
    std::optional<protocol::ChestPair> pairFor(const world::BlockEntity& entity, int x, int z);

    std::vector<std::uint8_t> encodeChunk(const world::Chunk& chunk, int cx = 0, int cz = 0);
    // готові байти плоского чанка, рахуються один раз
    const std::vector<std::uint8_t>& flatChunkPayload();
}  // namespace gc::server
