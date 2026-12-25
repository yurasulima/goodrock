#include "BlockStorage.hpp"

#include <utility>

#include "block/Blocks.hpp"

namespace gc::world {
    BlockStorage::BlockStorage(int radius, const ChunkSource& source) {
        for (int cx = -radius; cx <= radius; ++cx) {
            for (int cz = -radius; cz <= radius; ++cz) {
                chunks_.emplace(key(cx, cz), source.load(cx, cz));
            }
        }
    }

    std::int32_t BlockStorage::getBlock(int x, int y, int z) const {
        if (!Chunk::insideHeight(y)) {
            return airBlock();
        }
        const auto it = chunks_.find(key(x >> 4, z >> 4));
        if (it == chunks_.end()) {
            return airBlock();
        }
        return it->second.getBlock(x & 15, y, z & 15);
    }

    bool BlockStorage::setBlock(int x, int y, int z, std::int32_t block) {
        if (!Chunk::insideHeight(y)) {
            return false;
        }
        const auto it = chunks_.find(key(x >> 4, z >> 4));
        if (it == chunks_.end()) {
            return false;
        }
        it->second.setBlock(x & 15, y, z & 15, block);
        changes_.push_back({.x = x, .y = y, .z = z, .block = block});
        modified_.insert(it->first);
        return true;
    }

    std::vector<ChunkCopy> BlockStorage::beginSave() {
        saving_ = std::exchange(modified_, {});
        std::vector<ChunkCopy> copies;
        for (const auto id : saving_) {
            const int cx = static_cast<std::int32_t>(id >> 32);
            const int cz = static_cast<std::int32_t>(id);
            copies.push_back({.cx = cx, .cz = cz, .chunk = chunks_.at(id)});
        }
        return copies;
    }

    void BlockStorage::endSave(bool ok) {
        if (!ok) {
            modified_.merge(saving_);  // спробуємо ще раз
        }
        saving_.clear();
    }
}  // namespace gc::world
