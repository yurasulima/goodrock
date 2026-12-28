#pragma once

#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "Chunk.hpp"

namespace gc::world {
    std::string chunkKey(int cx, int cz);

    std::vector<std::uint8_t> packChunk(const Chunk& chunk);
    // std::out_of_range або std::runtime_error, якщо дані зіпсовані
    Chunk unpackChunk(std::span<const std::uint8_t> data);
}  // namespace gc::world
