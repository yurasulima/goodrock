#pragma once

#include <cstdint>

#include "Chunk.hpp"

namespace gc::world {
    // Замінює частину каменю в чанку на жили руди.
    // Жила може лежати на межі чанків: кожен чанк домальовує свою частину сам
    void placeOres(Chunk& chunk, int cx, int cz, std::uint32_t seed);
}  // namespace gc::world