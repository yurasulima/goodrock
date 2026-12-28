#pragma once

#include "world/gen/HillsGenerator.hpp"
#include "world/block/Blocks.hpp"

namespace gc::test {
    // звичайні пагорби, але без трави: щоб кущик не опинився саме там, де тест щось ставить
    class BareHills : public world::HillsGenerator {
    public:
        world::Chunk generate(int cx, int cz) const override {
            auto chunk = HillsGenerator::generate(cx, cz);
            for (int x = 0; x < world::Chunk::SIZE; ++x) {
                for (int z = 0; z < world::Chunk::SIZE; ++z) {
                    const int y = surfaceHeight(cx * world::Chunk::SIZE + x, cz * world::Chunk::SIZE + z) + 1;
                    if (chunk.getBlock(x, y, z) != world::blocks::WATER.hash) {
                        chunk.setBlock(x, y, z, world::airBlock());
                    }
                }
            }
            return chunk;
        }
    };
}  // namespace gc::test
