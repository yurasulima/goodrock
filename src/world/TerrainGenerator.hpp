#pragma once

#include "Chunk.hpp"

namespace gc::world {
    // y найвищого блока землі в цій точці
    int surfaceHeight(int x, int z);
    Chunk generateChunk(int cx, int cz);
}  // namespace gc::world
