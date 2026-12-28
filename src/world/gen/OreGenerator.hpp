#pragma once

#include <cstdint>
#include <span>

#include "world/Chunk.hpp"
#include "world/block/Blocks.hpp"

namespace gc::world {
    struct Ore {
        BlockId block;      // у камені
        BlockId deepBlock;  // у глибинному сланці
        int veins;          // скільки жил пробуємо покласти на чанк; ті, що поза каменем, пропадуть
        int size;           // приблизно стільки блоків у жилі, щонайбільше 32
        int minY, maxY;
    };

    // Замінює частину каменю й сланцю в чанку на жили руди.
    // Жила може лежати на межі чанків: кожен чанк домальовує свою частину сам
    void placeOres(Chunk& chunk, int cx, int cz, std::uint32_t seed, std::span<const Ore> ores);
}  // namespace gc::world
