#pragma once

#include <cstdint>
#include <vector>

#include "Chunk.hpp"

namespace gc::world {
    std::int32_t airBlock();
    Chunk makeFlatChunk();

    // Дані одного плоского чанка для мережі. Генерується один раз.
    const std::vector<std::uint8_t>& flatChunkPayload();
}