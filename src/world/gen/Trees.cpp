#include "Trees.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <utility>

#include "world/block/Blocks.hpp"

namespace gc::world {
    namespace {
        using enum Biome;

        struct Wood {
            std::int32_t log, leaves;
        };
        constexpr Wood OAK_WOOD{blocks::OAK_LOG.hash, blocks::OAK_LEAVES.hash};
        constexpr Wood BIRCH_WOOD{blocks::BIRCH_LOG.hash, blocks::BIRCH_LEAVES.hash};
        constexpr Wood SPRUCE_WOOD{blocks::SPRUCE_LOG.hash, blocks::SPRUCE_LEAVES.hash};
        constexpr Wood JUNGLE_WOOD{blocks::JUNGLE_LOG.hash, blocks::JUNGLE_LEAVES.hash};
        constexpr Wood BUSH_WOOD{blocks::JUNGLE_LOG.hash, blocks::OAK_LEAVES.hash};
        constexpr Wood ACACIA_WOOD{blocks::ACACIA_LOG.hash, blocks::ACACIA_LEAVES.hash};
        constexpr Wood DARK_OAK_WOOD{blocks::DARK_OAK_LOG.hash, blocks::DARK_OAK_LEAVES.hash};

        constexpr std::array ALL_LEAVES{blocks::OAK_LEAVES.hash,    blocks::BIRCH_LEAVES.hash,
                                        blocks::SPRUCE_LEAVES.hash, blocks::JUNGLE_LEAVES.hash,
                                        blocks::ACACIA_LEAVES.hash, blocks::DARK_OAK_LEAVES.hash};

        enum class Corners { NONE, SOME, ALL };

        // Малює одне дерево. Те, що поза чанком, просто пропускає
        class Painter {
        public:
            Painter(Chunk& chunk, const Wood& wood, JavaRandom& random) : chunk_{chunk}, wood_{wood}, random_{random} {}

            // шматок стовбура; листя, що вже тут росте, поступається йому
            void log(int x, int y, int z) {
                if (inside(x, y, z) && isFree(chunk_.getBlock(x, y, z))) {
                    chunk_.setBlock(x, y, z, wood_.log);
                }
            }

            // стовбур; width 2: чотири колоди поруч, на схилі кожна тягнеться до своєї землі
            void trunk(int x, int ground, int z, int height, int width = 1) {
                for (int dz = 0; dz < width; ++dz) {
                    for (int dx = 0; dx < width; ++dx) {
                        for (int y = ground + 1; y <= ground + height; ++y) {
                            log(x + dx, y, z + dz);
                        }
                        root(x + dx, ground, z + dz);
                    }
                }
            }

            // круг листя; width такий самий, як у стовбура
            void leaves(int x, int y, int z, int radius, Corners corners, int width = 1) {
                for (int dz = -radius; dz < radius + width; ++dz) {
                    for (int dx = -radius; dx < radius + width; ++dx) {
                        const bool edgeX = dx == -radius || dx == radius + width - 1;
                        const bool edgeZ = dz == -radius || dz == radius + width - 1;
                        if (radius > 0 && edgeX && edgeZ) {
                            // число беремо і поза чанком, щоб у сусіда вийшло те саме дерево
                            const bool lucky = corners == Corners::SOME && random_.nextInt(2) == 0;
                            if (corners != Corners::ALL && !lucky) {
                                continue;
                            }
                        }
                        if (inside(x + dx, y, z + dz) && chunk_.getBlock(x + dx, y, z + dz) == airBlock()) {
                            chunk_.setBlock(x + dx, y, z + dz, wood_.leaves);
                        }
                    }
                }
            }

        private:
            static bool inside(int x, int y, int z) {
                return x >= 0 && x < Chunk::SIZE && z >= 0 && z < Chunk::SIZE && Chunk::insideHeight(y);
            }
            static bool isFree(std::int32_t block) {
                return block == airBlock() || block == blocks::WATER.hash || std::ranges::contains(ALL_LEAVES, block);
            }

            // донизу до самої землі, а трава під стовбуром стає землею
            void root(int x, int y, int z) {
                while (inside(x, y, z) && isFree(chunk_.getBlock(x, y, z))) {
                    chunk_.setBlock(x, y--, z, wood_.log);
                }
                if (inside(x, y, z) && chunk_.getBlock(x, y, z) == blocks::GRASS.hash) {
                    chunk_.setBlock(x, y, z, blocks::DIRT.hash);
                }
            }

            Chunk& chunk_;
            Wood wood_;
            JavaRandom& random_;
        };

        // звичайна кругла крона: два широкі шари, над ними два вузькі
        void roundCrown(Painter& painter, int x, int top, int z, int extra = 0) {
            painter.leaves(x, top - 3, z, 2 + extra, Corners::SOME);
            painter.leaves(x, top - 2, z, 2 + extra, Corners::SOME);
            painter.leaves(x, top - 1, z, 1 + extra, Corners::SOME);
            painter.leaves(x, top, z, 1 + extra, Corners::NONE);
        }

        // пласка широка крона товстого дерева
        void broadCrown(Painter& painter, int x, int top, int z) {
            painter.leaves(x, top - 2, z, 2, Corners::NONE, 2);
            painter.leaves(x, top - 1, z, 3, Corners::SOME, 2);
            painter.leaves(x, top, z, 3, Corners::NONE, 2);
            painter.leaves(x, top + 1, z, 1, Corners::SOME, 2);
        }

        // ялина: гілки розширюються донизу кількома ярусами
        void spruceCrown(Painter& painter, int x, int top, int z, int layers, int widest) {
            int radius = 0;
            int limit = 1;
            int start = 0;
            for (int i = 0; i < layers; ++i) {
                painter.leaves(x, top - i, z, radius, Corners::NONE);
                if (radius < limit) {
                    ++radius;
                } else {
                    radius = start;
                    start = 1;
                    limit = std::min(limit + 1, widest);
                }
            }
        }
    }  // namespace

    std::optional<TreeKind> chooseTree(Biome biome, JavaRandom& random) {
        using enum TreeKind;
        // обидва числа беремо завжди
        const double here = random.nextDouble() * 16.;  // ділянок 4x4 у чанку 16
        const double kind = random.nextDouble();
        // perChunk: скільки дерев у середньому на чанк
        const auto grow = [here](double perChunk, TreeKind tree) {
            return here < perChunk ? std::optional{tree} : std::nullopt;
        };
        switch (biome) {
            case FOREST:
            case WOODED_HILLS:
                return grow(9., kind < 0.2 ? TreeKind::BIRCH : OAK);
            case FLOWER_FOREST:
                return grow(6., kind < 0.2 ? TreeKind::BIRCH : OAK);
            case BIRCH_FOREST:
            case BIRCH_HILLS:
                return grow(9., TreeKind::BIRCH);
            case TALL_BIRCH_FOREST:
            case TALL_BIRCH_HILLS:
                return grow(9., TALL_BIRCH);
            case DARK_FOREST:
            case DARK_FOREST_HILLS:
                return grow(14., kind < 0.7 ? DARK_OAK : kind < 0.85 ? TreeKind::BIRCH : OAK);
            case TAIGA:
            case TAIGA_HILLS:
            case TAIGA_MOUNTAINS:
            case SNOWY_TAIGA:
            case SNOWY_TAIGA_HILLS:
            case SNOWY_TAIGA_MOUNTAINS:
                return grow(9., kind < 0.33 ? PINE : SPRUCE);
            case GIANT_TAIGA:
            case GIANT_TAIGA_HILLS:
            case GIANT_SPRUCE_TAIGA:
            case GIANT_SPRUCE_HILLS:
                return grow(8., kind < 0.35 ? GIANT_SPRUCE : kind < 0.6 ? PINE : SPRUCE);
            case Biome::JUNGLE:
            case JUNGLE_HILLS:
            case MODIFIED_JUNGLE:
                return grow(14., kind < 0.1 ? GIANT_JUNGLE : kind < 0.5 ? JUNGLE_BUSH : TreeKind::JUNGLE);
            case BAMBOO_JUNGLE:
            case BAMBOO_HILLS:
                return grow(5., kind < 0.5 ? JUNGLE_BUSH : TreeKind::JUNGLE);
            case JUNGLE_EDGE:
            case MODIFIED_JUNGLE_EDGE:
                return grow(2., kind < 0.3 ? JUNGLE_BUSH : TreeKind::JUNGLE);
            case SAVANNA:
            case SAVANNA_PLATEAU:
                return grow(1., kind < 0.8 ? ACACIA : OAK);
            case SHATTERED_SAVANNA:
            case SHATTERED_PLATEAU:
                return grow(2., kind < 0.8 ? ACACIA : OAK);
            case SWAMP:
            case SWAMP_HILLS:
                return grow(2., SWAMP_OAK);
            case WOODED_MOUNTAINS:
                return grow(3., kind < 0.66 ? SPRUCE : OAK);
            case MOUNTAINS:
            case GRAVELLY_MOUNTAINS:
            case MODIFIED_GRAVELLY_MOUNTAINS:
                return grow(0.2, kind < 0.66 ? SPRUCE : OAK);
            case SNOWY_TUNDRA:
            case SNOWY_MOUNTAINS:
                return grow(0.1, SPRUCE);
            case PLAINS:
            case SUNFLOWER_PLAINS:
                return grow(0.05, OAK);
            case RIVER:
                return grow(0.1, OAK);
            default:
                return std::nullopt;
        }
    }

    void plantTree(Chunk& chunk, TreeKind kind, int x, int ground, int z, JavaRandom& random) {
        // спершу стовбур, потім листя довкола нього
        switch (kind) {
            case TreeKind::OAK: {
                Painter painter{chunk, OAK_WOOD, random};
                const int height = 4 + random.nextInt(3);
                painter.trunk(x, ground, z, height);
                roundCrown(painter, x, ground + height + 1, z);
                break;
            }
            case TreeKind::SWAMP_OAK: {
                Painter painter{chunk, OAK_WOOD, random};
                const int height = 5 + random.nextInt(4);
                painter.trunk(x, ground, z, height);
                roundCrown(painter, x, ground + height + 1, z, 1);
                break;
            }
            case TreeKind::BIRCH:
            case TreeKind::TALL_BIRCH: {
                Painter painter{chunk, BIRCH_WOOD, random};
                const int height = 5 + random.nextInt(3) + (kind == TreeKind::TALL_BIRCH ? random.nextInt(7) : 0);
                painter.trunk(x, ground, z, height);
                roundCrown(painter, x, ground + height + 1, z);
                break;
            }
            case TreeKind::SPRUCE: {
                Painter painter{chunk, SPRUCE_WOOD, random};
                const int height = 6 + random.nextInt(4);
                painter.trunk(x, ground, z, height);
                const int bare = 1 + random.nextInt(2);  // низ стовбура без гілок
                spruceCrown(painter, x, ground + height + 1, z, height + 1 - bare, 2 + random.nextInt(2));
                break;
            }
            case TreeKind::PINE: {
                Painter painter{chunk, SPRUCE_WOOD, random};
                const int height = 7 + random.nextInt(5);
                painter.trunk(x, ground, z, height);
                const int top = ground + height + 1;
                painter.leaves(x, top, z, 0, Corners::NONE);
                painter.leaves(x, top - 1, z, 1, Corners::NONE);
                painter.leaves(x, top - 2, z, 1, Corners::NONE);
                painter.leaves(x, top - 3, z, 2, Corners::NONE);
                painter.leaves(x, top - 4, z, 1, Corners::NONE);
                break;
            }
            case TreeKind::GIANT_SPRUCE: {
                Painter painter{chunk, SPRUCE_WOOD, random};
                const int height = 14 + random.nextInt(12);
                painter.trunk(x, ground, z, height, 2);
                const int layers = height / 2 + random.nextInt(5);
                for (int i = 0; i < layers; ++i) {
                    const int radius = std::min(i / 4 + i % 2, 3);  // конус із нерівними краями
                    painter.leaves(x, ground + height + 1 - i, z, radius, Corners::NONE, 2);
                }
                break;
            }
            case TreeKind::JUNGLE: {
                Painter painter{chunk, JUNGLE_WOOD, random};
                const int height = 5 + random.nextInt(9);
                painter.trunk(x, ground, z, height);
                roundCrown(painter, x, ground + height + 1, z);
                break;
            }
            case TreeKind::GIANT_JUNGLE: {
                Painter painter{chunk, JUNGLE_WOOD, random};
                const int height = 14 + random.nextInt(16);
                painter.trunk(x, ground, z, height, 2);
                broadCrown(painter, x, ground + height + 1, z);
                break;
            }
            case TreeKind::JUNGLE_BUSH: {
                Painter painter{chunk, BUSH_WOOD, random};
                painter.trunk(x, ground, z, 1);
                painter.leaves(x, ground + 1, z, 2, Corners::SOME);
                painter.leaves(x, ground + 2, z, 1, Corners::SOME);
                break;
            }
            case TreeKind::ACACIA: {
                Painter painter{chunk, ACACIA_WOOD, random};
                const int height = 5 + random.nextInt(3);
                const int straight = height - 2 - random.nextInt(2);  // далі стовбур зсувається вбік
                constexpr std::array<std::pair<int, int>, 4> WAYS{{{1, 0}, {-1, 0}, {0, 1}, {0, -1}}};
                const auto [dx, dz] = WAYS[static_cast<std::size_t>(random.nextInt(4))];
                painter.trunk(x, ground, z, straight);
                for (int y = straight; y <= height; ++y) {
                    painter.log(x + dx, ground + y, z + dz);
                }
                painter.leaves(x + dx, ground + height, z + dz, 3, Corners::NONE);
                painter.leaves(x + dx, ground + height + 1, z + dz, 2, Corners::NONE);
                break;
            }
            case TreeKind::DARK_OAK: {
                Painter painter{chunk, DARK_OAK_WOOD, random};
                const int height = 6 + random.nextInt(3);
                painter.trunk(x, ground, z, height, 2);
                broadCrown(painter, x, ground + height + 1, z);
                break;
            }
        }
    }
}  // namespace gc::world
