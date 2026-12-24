#include "BlockStorage.hpp"

#include "FlatGenerator.hpp"
#include "block/Blocks.hpp"

namespace gc::world {
    namespace {
        // поки що чанк має лише один sub-chunk
        bool insideHeight(int y) {
            return y >= 0 && y < Chunk::HEIGHT;
        }
    }

    BlockStorage::BlockStorage(int radius) {
        for (int cx = -radius; cx <= radius; ++cx) {
            for (int cz = -radius; cz <= radius; ++cz) {
                chunks_.emplace(key(cx, cz), makeFlatChunk());
            }
        }
    }


    std::int32_t BlockStorage::getBlock(int x, int y, int z) const {
        if (!insideHeight(y)) {
            return airBlock();
        }
        const auto it = chunks_.find(key(x >> 4, z >> 4));
        if (it == chunks_.end()) {
            return airBlock();
        }
        return it->second.getBlock(x & 15, y, z & 15);
    }

    bool BlockStorage::setBlock(int x, int y, int z, std::int32_t block) {
        if (!insideHeight(y)) {
            return false;
        }
        const auto it = chunks_.find(key(x >> 4, z >> 4));
        if (it == chunks_.end()) {
            return false;
        }
        it->second.setBlock(x & 15, y, z & 15, block);
        return true;
    }

}  // namespace gc::world