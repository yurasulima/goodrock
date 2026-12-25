#pragma once

#include <cstdint>
#include <vector>

#include "world/Chunk.hpp"

namespace gc::server {
    std::vector<std::uint8_t> encodeChunk(const world::Chunk& chunk);
    // готові байти плоского чанка, рахуються один раз
    const std::vector<std::uint8_t>& flatChunkPayload();
}  // namespace gc::server
