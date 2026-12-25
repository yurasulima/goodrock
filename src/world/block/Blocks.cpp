#include "Blocks.hpp"

#include <algorithm>

namespace gc::world {
    const Block* findBlock(std::int32_t hash) {
        const auto it = std::ranges::find(blocks::ALL, hash, &Block::hash);
        return it == blocks::ALL.end() ? nullptr : &*it;
    }

    bool isSolid(std::int32_t hash) {
        const auto* block = findBlock(hash);
        return !block || block->solid;
    }
}  // namespace gc::world
