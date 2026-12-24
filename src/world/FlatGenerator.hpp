#pragma once

#include <cstdint>
#include <vector>

#include "Chunk.hpp"

namespace gc::world {
    Chunk makeFlatChunk();
    Chunk generateChunk(int cx, int cz);
    // Дані одного плоского чанка для мережі. Генерується один раз.
    const std::vector<std::uint8_t>& flatChunkPayload();
}