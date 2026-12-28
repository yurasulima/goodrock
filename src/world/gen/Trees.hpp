#pragma once

#include <cstdint>
#include <vector>

#include "core/Types.hpp"
#include "world/Chunk.hpp"

namespace gc::world {
    struct Tree {
        int x, y, z;  // найнижчий блок стовбура
        int height;   // скільки колод
        std::int32_t log, leaves;
    };

    struct TreeBlock {
        core::BlockPos at;
        std::int32_t block;
    };

    // З чого складається дерево: спершу листя, потім стовбур.
    // Для того самого дерева відповідь завжди однакова
    std::vector<TreeBlock> treeBlocks(const Tree& tree);

    // малює ту частину дерева, що потрапляє в цей чанк
    void placeTree(Chunk& chunk, int cx, int cz, const Tree& tree);
}  // namespace gc::world
