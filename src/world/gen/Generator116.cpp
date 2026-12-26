#include "Generator116.hpp"

#include <algorithm>
#include <bitset>
#include <cmath>
#include <cstdlib>
#include <optional>
#include <utility>

#include "Trees.hpp"
#include "world/OreGenerator.hpp"
#include "world/block/Blocks.hpp"

namespace gc::world {
    namespace {
        using enum Biome;

        constexpr int CELL = 4;         // вузли щільності й біоми стоять через стільки блоків
        constexpr int CELL_HEIGHT = 8;  // а вгору вузли через стільки
        constexpr int TOP = (Generator116::NODES_Y - 1) * CELL_HEIGHT;  // вище цього завжди повітря
        constexpr int SEA_LEVEL = 63;   // перший блок над водою
        constexpr int DEEPSLATE_TOP = 8;  // від 0 до 8 сланець упереміш із каменем
        constexpr int BEDROCK_LAYERS = 5;

        // Рельєф рахуємо на клітинку далі за межі чанка: там стоять дерева, чиї гілки дістають до нас
        constexpr int NODES = Chunk::SIZE / CELL + 3;
        static_assert(TREE_REACH <= CELL);

        constexpr Ore ORES[]{
                {.block = blocks::COAL_ORE,
                 .deepBlock = blocks::DEEPSLATE_COAL_ORE,
                 .veins = 24,
                 .size = 17,
                 .minY = 0,
                 .maxY = 128},
                {.block = blocks::IRON_ORE,
                 .deepBlock = blocks::DEEPSLATE_IRON_ORE,
                 .veins = 30,
                 .size = 9,
                 .minY = -64,
                 .maxY = 64},
                {.block = blocks::GOLD_ORE,
                 .deepBlock = blocks::DEEPSLATE_GOLD_ORE,
                 .veins = 5,
                 .size = 9,
                 .minY = -64,
                 .maxY = 32},
                {.block = blocks::DIAMOND_ORE,
                 .deepBlock = blocks::DEEPSLATE_DIAMOND_ORE,
                 .veins = 4,
                 .size = 8,
                 .minY = -64,
                 .maxY = 16},
        };

        // чим вкрита земля: верхній блок, під ним, і дно глибоко під водою
        struct Soil {
            std::int32_t top, under, seabed;
        };
        constexpr Soil GRASSY{blocks::GRASS.hash, blocks::DIRT.hash, blocks::GRAVEL.hash};
        constexpr Soil SANDY{blocks::SAND.hash, blocks::SAND.hash, blocks::GRAVEL.hash};
        constexpr Soil STONY{blocks::STONE.hash, blocks::STONE.hash, blocks::GRAVEL.hash};
        constexpr Soil GRAVELLY{blocks::GRAVEL.hash, blocks::GRAVEL.hash, blocks::GRAVEL.hash};
        constexpr Soil COARSE{blocks::COARSE_DIRT.hash, blocks::DIRT.hash, blocks::GRAVEL.hash};
        constexpr Soil PODZOL{blocks::PODZOL.hash, blocks::DIRT.hash, blocks::GRAVEL.hash};
        constexpr Soil MYCELIUM{blocks::MYCELIUM.hash, blocks::DIRT.hash, blocks::GRAVEL.hash};
        constexpr Soil SNOWY{blocks::SNOW.hash, blocks::DIRT.hash, blocks::GRAVEL.hash};
        constexpr Soil WARM_SEA{blocks::SAND.hash, blocks::SAND.hash, blocks::SAND.hash};
        constexpr Soil LUKEWARM_SEA{blocks::GRASS.hash, blocks::DIRT.hash, blocks::SAND.hash};
        constexpr Soil RED_SANDY{blocks::RED_SAND.hash, blocks::HARDENED_CLAY.hash, blocks::HARDENED_CLAY.hash};

        // noise приблизно від -8 до 8, через нього в одному біомі трапляються різні плями
        Soil soilOf(Biome biome, double noise) {
            switch (biome) {
                case DESERT:
                case DESERT_HILLS:
                case DESERT_LAKES:
                case BEACH:
                case SNOWY_BEACH:
                    return SANDY;
                case STONE_SHORE:
                    return STONY;
                case MOUNTAINS:
                    return noise > 1. ? STONY : GRASSY;
                case GRAVELLY_MOUNTAINS:
                case MODIFIED_GRAVELLY_MOUNTAINS:
                    return noise < -1. || noise > 2. ? GRAVELLY : noise > 1. ? STONY : GRASSY;
                case GIANT_TAIGA:
                case GIANT_TAIGA_HILLS:
                case GIANT_SPRUCE_TAIGA:
                case GIANT_SPRUCE_HILLS:
                    return noise > 1.75 ? COARSE : noise > -0.95 ? PODZOL : GRASSY;
                case SHATTERED_SAVANNA:
                case SHATTERED_PLATEAU:
                    return noise > 1.75 ? STONY : noise > -0.5 ? COARSE : GRASSY;
                case MUSHROOM_FIELDS:
                case MUSHROOM_SHORE:
                    return MYCELIUM;
                case ICE_SPIKES:
                    return SNOWY;
                case WARM_OCEAN:
                case DEEP_WARM_OCEAN:
                    return WARM_SEA;
                case LUKEWARM_OCEAN:
                case DEEP_LUKEWARM_OCEAN:
                    return LUKEWARM_SEA;
                default:
                    return isBadlands(biome) ? RED_SANDY : GRASSY;
            }
        }

        double mix(double t, double from, double to) {
            return from + t * (to - from);
        }

        // Великі координати згортаються: сам шум повторюється кожні 256 клітинок,
        // тож значення те саме, а число не виходить за межі int
        double wrap(double value) {
            constexpr double PERIOD = 33554432.;
            return value - std::floor(value / PERIOD + 0.5) * PERIOD;
        }

        // кілька шумів різного масштабу разом
        double sum(const std::vector<PerlinNoise>& octaves, double x, double y, double z, double yScale) {
            double total = 0.;
            double scale = 1.;
            for (const auto& octave : octaves) {
                const double yStep = yScale * scale;
                total += octave.at(wrap(x * scale), wrap(y * scale), wrap(z * scale), yStep, y * scale) / scale;
                scale /= 2.;
            }
            return total;
        }

        // щільність в одному стовпці блоків між чотирма стовпцями вузлів
        Generator116::Column between(const Generator116::Column& northWest, const Generator116::Column& northEast,
                                     const Generator116::Column& southWest, const Generator116::Column& southEast,
                                     double tx, double tz) {
            Generator116::Column column;
            for (std::size_t i = 0; i < column.size(); ++i) {
                column[i] = mix(tz, mix(tx, northWest[i], northEast[i]), mix(tx, southWest[i], southEast[i]));
            }
            return column;
        }

        // де в стовпці камінь
        std::bitset<TOP> solidIn(const Generator116::Column& column) {
            std::bitset<TOP> solid;
            for (int i = 0; i + 1 < Generator116::NODES_Y; ++i) {
                for (int y = 0; y < CELL_HEIGHT; ++y) {
                    const double density = mix(static_cast<double>(y) / CELL_HEIGHT, column[i], column[i + 1]);
                    solid[i * CELL_HEIGHT + y] = density > 0.;
                }
            }
            return solid;
        }

        // щільність у стовпці чанка; x, z від -4 до 19
        Generator116::Column columnAt(const std::vector<Generator116::Column>& nodes, int x, int z) {
            const auto* corner = &nodes[static_cast<std::size_t>((z + CELL) / CELL * NODES + (x + CELL) / CELL)];
            return between(corner[0], corner[1], corner[NODES], corner[NODES + 1], (x & 3) / 4., (z & 3) / 4.);
        }

        int highest(const std::bitset<TOP>& solid) {
            int y = TOP - 1;
            while (y > 0 && !solid[y]) {
                --y;
            }
            return y;
        }

        // Вкриває камінь ґрунтом: зверху вниз, і заново щоразу, як під повітрям чи водою є камінь.
        // depth: товщина ґрунту в цьому стовпці
        void coverColumn(Chunk& chunk, int x, int z, const std::bitset<TOP>& solid, Biome biome, const Soil& soil,
                         int depth, JavaRandom& random) {
            const bool badlands = isBadlands(biome);
            std::int32_t top = soil.top;
            std::int32_t under = soil.under;
            int left = -1;  // скільки ще блоків ґрунту; -1: чекаємо на поверхню
            for (int y = highest(solid); y >= 0; --y) {
                if (!solid[y]) {
                    if (y >= SEA_LEVEL) {
                        left = -1;
                    }
                    continue;
                }
                if (left == -1) {
                    if (depth <= 0) {
                        top = blocks::STONE.hash;  // тонкий ґрунт: голий камінь
                        under = blocks::STONE.hash;
                    } else if (y >= SEA_LEVEL - 4 && y <= SEA_LEVEL + 1) {
                        top = soil.top;
                        under = soil.under;
                    }
                    left = badlands ? 15 : depth;
                    if (y >= SEA_LEVEL - 1) {
                        const bool mesa = badlands && y > SEA_LEVEL + 3 + depth;  // пісок лише внизу
                        chunk.setBlock(x, y, z, mesa ? blocks::HARDENED_CLAY.hash : top);
                    } else if (y < SEA_LEVEL - 7 - depth) {
                        top = blocks::STONE.hash;
                        under = blocks::STONE.hash;
                        chunk.setBlock(x, y, z, soil.seabed);
                    } else {
                        chunk.setBlock(x, y, z, under);
                    }
                } else if (left > 0) {
                    --left;
                    if (under != blocks::STONE.hash) {
                        chunk.setBlock(x, y, z, under);
                    }
                    if (left == 0 && under == blocks::SAND.hash && depth > 1) {
                        left = random.nextInt(4) + std::max(0, y - SEA_LEVEL);
                        under = blocks::SANDSTONE.hash;
                    }
                }
            }
        }

        // від 0 до 8 сланець поступово переходить у камінь, внизу світу нерівний бедрок
        void fillBottom(Chunk& chunk, int cx, int cz, std::uint32_t seed) {
            JavaRandom random{static_cast<std::uint64_t>(cx) * 341873128712ull +
                              static_cast<std::uint64_t>(cz) * 132897987541ull + seed};
            for (int x = 0; x < Chunk::SIZE; ++x) {
                for (int z = 0; z < Chunk::SIZE; ++z) {
                    for (int y = 0; y < DEEPSLATE_TOP; ++y) {
                        if (chunk.getBlock(x, y, z) == blocks::STONE.hash && random.nextInt(DEEPSLATE_TOP) >= y) {
                            chunk.setBlock(x, y, z, blocks::DEEPSLATE.hash);
                        }
                    }
                    for (int y = 0; y < BEDROCK_LAYERS; ++y) {
                        if (random.nextInt(BEDROCK_LAYERS) >= y) {
                            chunk.setBlock(x, Chunk::MIN_Y + y, z, blocks::BEDROCK.hash);
                        }
                    }
                }
            }
        }
    }  // namespace

    // Біом окремого блока. Клітинки біомів по 4 блоки, тож щоб межа не йшла сходинками,
    // середина кожної клітинки трохи зсунута, і блок бере найближчу
    class BlockBiomes {
    public:
        BlockBiomes(const BiomeGrid& grid, int cx, int cz, std::uint32_t seed)
            : firstX_{cx * CELL - 2}, firstZ_{cz * CELL - 2} {
            for (int z = 0; z < SIDE; ++z) {
                for (int x = 0; x < SIDE; ++x) {
                    const int cellX = firstX_ + x;
                    const int cellZ = firstZ_ + z;
                    JavaRandom random{static_cast<std::uint64_t>(cellX) * 341873128712ull +
                                      static_cast<std::uint64_t>(cellZ) * 132897987541ull + seed};
                    cells_[z * SIDE + x] = {.biome = grid.biome(cellX, cellZ),
                                            .x = (x - 2) * CELL + 2. + (random.nextDouble() - 0.5) * 3.6,
                                            .z = (z - 2) * CELL + 2. + (random.nextDouble() - 0.5) * 3.6};
                }
            }
        }

        // x, z від -4 до 19
        Biome at(int x, int z) const {
            const int west = (x + 6) / CELL;
            const int north = (z + 6) / CELL;
            const Cell* nearest = nullptr;
            double best = 0.;
            for (const int cellZ : {north, north + 1}) {
                for (const int cellX : {west, west + 1}) {
                    const Cell& cell = cells_[cellZ * SIDE + cellX];
                    const double dx = cell.x - x;
                    const double dz = cell.z - z;
                    const double distance = dx * dx + dz * dz;
                    if (nearest == nullptr || distance < best) {
                        nearest = &cell;
                        best = distance;
                    }
                }
            }
            return nearest->biome;
        }

    private:
        static constexpr int SIDE = Chunk::SIZE / CELL + 4;
        struct Cell {
            Biome biome;
            double x, z;
        };
        int firstX_, firstZ_;
        std::array<Cell, SIDE * SIDE> cells_;
    };

    Generator116::Generator116(std::uint32_t seed) : seed_{seed}, biomes_{seed}, spawn_{} {
        JavaRandom random{seed};
        low_ = makeOctaves<PerlinNoise>(random, 16);
        high_ = makeOctaves<PerlinNoise>(random, 16);
        choice_ = makeOctaves<PerlinNoise>(random, 8);
        soil_ = makeOctaves<SimplexNoise>(random, 4);
        random.skip(262 * 10);  // в 1.16 тут ще один шум, на рельєф він не впливає
        offset_ = makeOctaves<PerlinNoise>(random, 16);
        spawn_ = findSpawn();
    }

    double Generator116::blendedNoise(int nodeX, int nodeY, int nodeZ) const {
        constexpr double SCALE = 684.412 * 0.9999999814507745;
        constexpr double WIDE = SCALE / 80.;
        constexpr double TALL = SCALE / 160.;
        // третій шум вирішує, скільки взяти від першого, а скільки від другого
        const double choice = 0.5 + 0.05 * sum(choice_, nodeX * WIDE, nodeY * TALL, nodeZ * WIDE, TALL);
        const auto part = [&](const std::vector<PerlinNoise>& octaves) {
            return sum(octaves, nodeX * SCALE, nodeY * SCALE, nodeZ * SCALE, SCALE) / 512.;
        };
        if (choice <= 0.) {
            return part(low_);
        }
        if (choice >= 1.) {
            return part(high_);
        }
        return mix(choice, part(low_), part(high_));
    }

    // великі плавні хвилі, що піднімають або опускають землю
    double Generator116::heightOffset(int nodeX, int nodeZ) const {
        double value = 0.;
        double scale = 200.;
        double weight = 1. / 8000.;
        for (const auto& octave : offset_) {
            value += octave.flatAt(wrap(nodeX * scale), wrap(nodeZ * scale)) * weight;
            scale /= 2.;
            weight *= 2.;
        }
        value = (value < 0. ? value * -0.3 : value) * 3. - 2.;
        return value < 0. ? value * 17. / 64. / 28. : std::min(value, 1.) * 17. / 64. / 40.;
    }

    Generator116::Slope Generator116::slopeAt(const BiomeGrid& biomes, int nodeX, int nodeZ) const {
        // висота й горбистість: середнє з біомів навколо, ближчі важать більше
        const float centerDepth = reliefOf(biomes.biome(nodeX, nodeZ)).depth;
        double depth = 0.;
        double scale = 0.;
        double total = 0.;
        for (int dz = -2; dz <= 2; ++dz) {
            for (int dx = -2; dx <= 2; ++dx) {
                const auto relief = reliefOf(biomes.biome(nodeX + dx, nodeZ + dz));
                double weight = 10. / std::sqrt(dx * dx + dz * dz + 0.2) / (relief.depth + 2.);
                if (relief.depth > centerDepth) {
                    weight /= 2.;  // щоб біля гір лишалися долини
                }
                depth += relief.depth * weight;
                scale += relief.scale * weight;
                total += weight;
            }
        }
        const double base = (depth / total * 4. - 1.) / 8. * 17. / 64.;
        return {.steepness = 96. / (scale / total * 0.9 + 0.1), .height = base + heightOffset(nodeX, nodeZ)};
    }

    std::vector<Generator116::Column> Generator116::nodeColumns(const BiomeGrid& biomes, int firstX, int firstZ,
                                                                int side) const {
        // Сам шум ніколи не більший за 256. Де нахил сильніший, відповідь відома й без шуму,
        // а шум тут найдорожчий: на рівнині це пропускає три чверті роботи
        constexpr double LOUDEST = 256.;
        constexpr int SLIDE = 3;  // стільки верхніх вузлів стелі тягнуть униз

        std::vector<Slope> slopes;
        int lowest = NODES_Y;  // між цими висотами потрібен шум
        int highestNode = 0;
        for (int z = 0; z < side; ++z) {
            for (int x = 0; x < side; ++x) {
                const auto& slope = slopes.emplace_back(slopeAt(biomes, firstX + x, firstZ + z));
                for (int y = 0; y < NODES_Y; ++y) {
                    const double pull = slope.pull(y);
                    const bool surelyStone = pull > LOUDEST && y < NODES_Y - SLIDE;
                    if (!surelyStone && pull >= -LOUDEST) {
                        lowest = std::min(lowest, y);
                        highestNode = std::max(highestNode, y);
                    }
                }
            }
        }
        // ще по одному вузлу з кожного боку: значення між вузлами залежить від обох
        --lowest;
        ++highestNode;

        std::vector<Column> columns(slopes.size());
        for (std::size_t i = 0; i < slopes.size(); ++i) {
            const int x = firstX + static_cast<int>(i) % side;
            const int z = firstZ + static_cast<int>(i) / side;
            for (int y = 0; y < NODES_Y; ++y) {
                double density = slopes[i].pull(y);
                if (y >= lowest && y <= highestNode) {
                    density += blendedNoise(x, y, z);
                }
                // біля самої стелі земля зникає зовсім
                columns[i][y] = mix(std::min(static_cast<double>(NODES_Y - 1 - y) / SLIDE, 1.), -10., density);
            }
        }
        return columns;
    }

    double Generator116::soilNoise(int x, int z) const {
        double value = 0.;
        double scale = 1. / 16.;
        double weight = 1. / 15.;
        for (const auto& octave : soil_) {
            value += octave.at(x * scale, z * scale) * weight;
            scale /= 2.;
            weight *= 2.;
        }
        return value * 0.55 * 15.;
    }

    int Generator116::surfaceHeight(int x, int z) const {
        const int nodeX = x >> 2;
        const int nodeZ = z >> 2;
        const auto biomes = biomes_.load({nodeX - 2, nodeZ - 2, 6, 6});
        const auto nodes = nodeColumns(biomes, nodeX, nodeZ, 2);
        return highest(solidIn(between(nodes[0], nodes[1], nodes[2], nodes[3], (x & 3) / 4., (z & 3) / 4.)));
    }

    // Дерева ростуть по одному на ділянці 4x4. Що де росте, залежить лише від самої ділянки,
    // тому сусідні чанки малюють те саме дерево, кожен свою частину
    void Generator116::plantTrees(Chunk& chunk, int cx, int cz, const BlockBiomes& biomes,
                                  const std::vector<Column>& nodes) const {
        for (int plotZ = -1; plotZ <= Chunk::SIZE / CELL; ++plotZ) {
            for (int plotX = -1; plotX <= Chunk::SIZE / CELL; ++plotX) {
                // ще одне перемішування, щоб сусідні ділянки не були схожі
                JavaRandom mixer{static_cast<std::uint64_t>(cx * CELL + plotX) * 341873128712ull +
                                 static_cast<std::uint64_t>(cz * CELL + plotZ) * 132897987541ull + seed_ + 1};
                JavaRandom random{static_cast<std::uint64_t>(mixer.nextDouble() * 1e15)};
                const int x = plotX * CELL + random.nextInt(CELL - 1);
                const int z = plotZ * CELL + random.nextInt(CELL - 1);
                const auto biome = biomes.at(x, z);
                const auto tree = chooseTree(biome, random);
                if (!tree) {
                    continue;
                }
                const int worldX = cx * Chunk::SIZE + x;
                const int worldZ = cz * Chunk::SIZE + z;
                const bool atSpawn = std::abs(worldX - spawn_.x) < 3 && std::abs(worldZ - spawn_.z) < 3;
                const double noise = soilNoise(worldX, worldZ);
                const auto top = soilOf(biome, noise).top;
                const bool fertile = noise > -6. &&  // інакше ґрунту може не бути зовсім
                                     (top == blocks::GRASS.hash || top == blocks::PODZOL.hash ||
                                      top == blocks::COARSE_DIRT.hash);
                const int ground = highest(solidIn(columnAt(nodes, x, z)));
                if (fertile && !atSpawn && ground >= SEA_LEVEL - 1) {
                    plantTree(chunk, *tree, x, ground, z, random);
                }
            }
        }
    }

    // найближча до початку координат суша, бажано там, де ростуть дерева
    core::BlockPos Generator116::findSpawn() const {
        constexpr int RADIUS = 256;  // у клітинках біомів, тобто 1024 блоки
        constexpr int STEP = 4;
        const auto biomes = biomes_.load({-RADIUS, -RADIUS, 2 * RADIUS + 1, 2 * RADIUS + 1});
        std::optional<core::BlockPos> anyLand;
        for (int radius = 0; radius <= RADIUS; radius += STEP) {
            for (int cellZ = -radius; cellZ <= radius; cellZ += STEP) {
                for (int cellX = -radius; cellX <= radius; cellX += STEP) {
                    if (std::max(std::abs(cellX), std::abs(cellZ)) != radius) {
                        continue;  // середину вже перевірили
                    }
                    const auto biome = biomes.biome(cellX, cellZ);
                    if (isOceanic(biome) || biome == RIVER || biome == FROZEN_RIVER) {
                        continue;
                    }
                    const int x = cellX * CELL;
                    const int z = cellZ * CELL;
                    if (const int ground = surfaceHeight(x, z); ground >= SEA_LEVEL) {
                        const core::BlockPos place{x, ground + 1, z};
                        // ті самі біоми, що й у 1.16
                        constexpr std::array GOOD{FOREST, PLAINS, TAIGA, TAIGA_HILLS, WOODED_HILLS, JUNGLE, JUNGLE_HILLS};
                        if (std::ranges::contains(GOOD, biome)) {
                            return place;
                        }
                        if (!anyLand) {
                            anyLand = place;
                        }
                    }
                }
            }
        }
        if (anyLand) {
            return *anyLand;
        }
        return {0, std::max(surfaceHeight(0, 0) + 1, SEA_LEVEL), 0};
    }

    Chunk Generator116::generate(int cx, int cz) const {
        const auto biomes = biomes_.load({cx * CELL - 3, cz * CELL - 3, NODES + 4, NODES + 4});

        const auto nodes = nodeColumns(biomes, cx * CELL - 1, cz * CELL - 1, NODES);

        std::array<std::bitset<TOP>, Chunk::SIZE * Chunk::SIZE> solid;
        std::bitset<TOP> everywhere;  // висоти, де камінь у всьому чанку
        everywhere.set();
        for (int z = 0; z < Chunk::SIZE; ++z) {
            for (int x = 0; x < Chunk::SIZE; ++x) {
                auto& column = solid[z * Chunk::SIZE + x];
                column = solidIn(columnAt(nodes, x, z));
                everywhere &= column;
            }
        }

        // Куби, які цілком під землею, одразу створюємо повними: так набагато швидше, ніж по блоку
        int fullTo = 0;
        while (fullTo < TOP && everywhere[fullTo]) {
            ++fullTo;
        }
        fullTo -= fullTo % Chunk::SIZE;
        std::vector<PalettedStorage> cubes;
        cubes.reserve(Chunk::SUB_CHUNKS);
        for (int i = 0; i < Chunk::SUB_CHUNKS; ++i) {
            const int bottom = Chunk::MIN_Y + i * Chunk::SIZE;
            cubes.emplace_back(bottom < 0        ? blocks::DEEPSLATE.hash
                               : bottom < fullTo ? blocks::STONE.hash
                                                 : airBlock());
        }
        Chunk chunk{std::move(cubes)};

        const BlockBiomes blockBiomes{biomes, cx, cz, seed_};
        JavaRandom random{static_cast<std::uint64_t>(cx) * 341873128712ull +
                          static_cast<std::uint64_t>(cz) * 132897987541ull};
        for (int x = 0; x < Chunk::SIZE; ++x) {
            for (int z = 0; z < Chunk::SIZE; ++z) {
                const auto& column = solid[z * Chunk::SIZE + x];
                const int last = std::max(highest(column), SEA_LEVEL - 1);
                for (int y = fullTo; y <= last; ++y) {
                    if (column[y]) {
                        chunk.setBlock(x, y, z, blocks::STONE.hash);
                    } else if (y < SEA_LEVEL) {
                        chunk.setBlock(x, y, z, blocks::WATER.hash);
                    }
                }
                const double noise = soilNoise(cx * Chunk::SIZE + x, cz * Chunk::SIZE + z);
                const int depth = static_cast<int>(noise / 3. + 3. + random.nextDouble() * 0.25);
                const auto biome = blockBiomes.at(x, z);
                coverColumn(chunk, x, z, column, biome, soilOf(biome, noise), depth, random);
            }
        }
        plantTrees(chunk, cx, cz, blockBiomes, nodes);
        fillBottom(chunk, cx, cz, seed_);
        placeOres(chunk, cx, cz, seed_, ORES);
        return chunk;
    }
}  // namespace gc::world
