#pragma once

#include <cstdint>
#include <vector>

#include "Chunk.hpp"

namespace gc::world {
    Chunk makeFlatChunk();
    Chunk generateChunk(int cx, int cz); 
}