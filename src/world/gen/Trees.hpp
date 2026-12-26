#pragma once

#include <optional>

#include "Biomes116.hpp"
#include "Noise.hpp"
#include "world/Chunk.hpp"

namespace gc::world {
    enum class TreeKind {
        OAK,
        SWAMP_OAK,
        BIRCH,
        TALL_BIRCH,
        SPRUCE,
        PINE,
        GIANT_SPRUCE,
        JUNGLE,
        GIANT_JUNGLE,
        JUNGLE_BUSH,
        ACACIA,
        DARK_OAK,
    };

    // жодне дерево не дістає далі від свого стовбура
    inline constexpr int TREE_REACH = 4;

    // Яке дерево росте на ділянці 4x4 у цьому біомі; nullopt: ніякого
    std::optional<TreeKind> chooseTree(Biome biome, JavaRandom& random);

    // Малює дерево, що стоїть на блоці x, ground, z. Координати від кута чанка, тож стовбур може бути
    // й у сусіда: тоді в чанк потраплять лише ті гілки, що до нього дістають
    void plantTree(Chunk& chunk, TreeKind kind, int x, int ground, int z, JavaRandom& random);
}  // namespace gc::world
