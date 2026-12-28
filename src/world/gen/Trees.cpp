#include "Trees.hpp"

#include <cstdlib>

#include "Random.hpp"
#include "world/block/Blocks.hpp"

namespace gc::world {
    std::vector<TreeBlock> treeBlocks(const Tree& tree) {
        std::vector<TreeBlock> result;
        Random random{chunkSeed(tree.x, tree.z, static_cast<std::uint32_t>(tree.height))};

        // крона має чотири шари: два широкі довкола верху стовбура і два вузькі над ними
        const int crown = tree.y + tree.height - 3;
        for (int layer = 0; layer < 4; ++layer) {
            const int radius = layer < 2 ? 2 : 1;
            for (int dx = -radius; dx <= radius; ++dx) {
                for (int dz = -radius; dz <= radius; ++dz) {
                    const bool corner = std::abs(dx) == radius && std::abs(dz) == radius;
                    // на верхівці кутів немає, нижче вони є через раз, тож дерева трохи різні
                    if (corner && (layer == 3 || random.unit() < 0.5f)) {
                        continue;
                    }
                    result.push_back({{tree.x + dx, crown + layer, tree.z + dz}, tree.leaves});
                }
            }
        }
        for (int i = 0; i < tree.height; ++i) {
            result.push_back({{tree.x, tree.y + i, tree.z}, tree.log});
        }
        return result;
    }

    void placeTree(Chunk& chunk, int cx, int cz, const Tree& tree) {
        for (const auto& [at, block] : treeBlocks(tree)) {
            const bool ours = at.x >> 4 == cx && at.z >> 4 == cz && Chunk::insideHeight(at.y);
            if (!ours) {
                continue;  // цю частину домалює сусідній чанк
            }
            const int x = at.x & 15;
            const int z = at.z & 15;
            // листя росте лише в порожньому місці, а стовбур пробивається крізь листя й траву
            if (block == tree.log || chunk.getBlock(x, at.y, z) == airBlock()) {
                chunk.setBlock(x, at.y, z, block);
            }
        }
        if (tree.x >> 4 == cx && tree.z >> 4 == cz) {
            chunk.setBlock(tree.x & 15, tree.y - 1, tree.z & 15, blocks::DIRT.hash);  // під стовбуром дерну немає
        }
    }
}  // namespace gc::world
