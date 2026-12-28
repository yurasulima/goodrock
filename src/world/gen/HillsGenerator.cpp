#include "HillsGenerator.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>

#include "OreGenerator.hpp"
#include "Random.hpp"
#include "Trees.hpp"
#include "world/block/Blocks.hpp"

namespace gc::world {
    namespace {
        constexpr int SPAWN = 8;  // центр рівного майданчика
        constexpr int SPAWN_HEIGHT = 15;
        constexpr int WATER_LEVEL = 13;  // y найвищого блока води в озерах

        constexpr int RIVER_REGION = 160;       // у кожному такому квадраті може початися одна річка
        constexpr int RIVER_LENGTH = 160;       // найдовша річка, у блоках
        constexpr int RIVER_BANK = 12;          // на скільки блоків від води річка змінює береги
        constexpr float RIVER_POND = 5.f;       // радіус ставка, яким річка закінчується
        constexpr float RIVER_SPRING = 30.f;    // нижче цієї висоти річки не починаються

        // вода, що переливається через край уступу, і вода, що падає під ним
        constexpr BlockId SPILLING_WATER = blockId("minecraft:flowing_water", {{.key = "liquid_depth", .value = 1}});
        constexpr BlockId FALLING_WATER = blockId("minecraft:flowing_water", {{.key = "liquid_depth", .value = 8}});

        constexpr Ore ORES[]{
                {.block = blocks::COAL_ORE,
                 .deepBlock = blocks::DEEPSLATE_COAL_ORE,
                 .veins = 24,
                 .size = 17,
                 .minY = 1,
                 .maxY = 64},
                {.block = blocks::IRON_ORE,
                 .deepBlock = blocks::DEEPSLATE_IRON_ORE,
                 .veins = 16,
                 .size = 9,
                 .minY = 1,
                 .maxY = 48},
        };

        // «випадкове» число від 0 до 1, завжди однакове для тієї самої точки
        float randomAt(std::uint32_t seed, int x, int z) {
            std::uint32_t h = seed;
            h ^= static_cast<std::uint32_t>(x) * 374761393u;
            h = (h ^ (h >> 15)) * 2246822519u;
            h ^= static_cast<std::uint32_t>(z) * 668265263u;
            h = (h ^ (h >> 13)) * 3266489917u;
            h ^= h >> 16;
            return static_cast<float>(h & 0xffffff) / 16777216.f;
        }

        // плавно від 0 до 1, без зламу на краях
        float smooth(float t) {
            return t * t * (3.f - 2.f * t);
        }

        // випадкові висоти у вузлах сітки, між ними плавний перехід;
        // крок сітки 2^shift блоків
        float noise(std::uint32_t seed, int x, int z, int shift) {
            const int size = 1 << shift;
            const int nodeX = x >> shift;
            const int nodeZ = z >> shift;
            const float tx = smooth(static_cast<float>(x & (size - 1)) / static_cast<float>(size));
            const float tz = smooth(static_cast<float>(z & (size - 1)) / static_cast<float>(size));

            const float north = std::lerp(randomAt(seed, nodeX, nodeZ), randomAt(seed, nodeX + 1, nodeZ), tx);
            const float south = std::lerp(randomAt(seed, nodeX, nodeZ + 1), randomAt(seed, nodeX + 1, nodeZ + 1), tx);
            return std::lerp(north, south, tz);
        }

        // Чи росте тут кущик трави. Трава стоїть острівцями: десь її багато, а десь майже немає
        bool hasShortGrass(std::uint32_t seed, int x, int z) {
            const float patch = noise(seed + 1, x, z, 4);
            return randomAt(seed + 2, x, z) < patch * patch * 0.6f;
        }

        // Великі форми: пагорби, а зрідка високі схили. Саме за ними річка шукає, куди текти
        float landAt(std::uint32_t seed, int x, int z) {
            const float hills = noise(seed, x, z, 6);
            const float ridge = noise(seed + 5, x, z, 8);
            // схил є лише там, де шум великий, решта світу лишається з пагорбами
            const float mountain = smooth(std::clamp((ridge - 0.65f) / 0.25f, 0.f, 1.f));
            return 8.f + hills * hills * 48.f + mountain * 70.f;
        }

        // висота землі, поки річок ще немає
        int naturalHeight(std::uint32_t seed, int x, int z) {
            const float height = landAt(seed, x, z)
                                 + noise(seed, x, z, 4) * 8.f   // горбки
                                 + noise(seed, x, z, 3) * 2.f;  // дрібні нерівності

            // біля спавну рівно, далі плавно переходить у пагорби
            const float dx = static_cast<float>(x) - SPAWN;
            const float dz = static_cast<float>(z) - SPAWN;
            const float distance = std::sqrt(dx * dx + dz * dz);
            const float t = smooth(std::clamp((distance - 24.f) / 40.f, 0.f, 1.f));
            return static_cast<int>(std::lerp(static_cast<float>(SPAWN_HEIGHT), height, t));
        }

        // Річка це ланцюжок точок, по одній на блок шляху
        struct RiverPoint {
            float x, z;
            float radius;
            int water;  // y верхнього блока води
        };

        // Річка, що починається в цьому квадраті. Вона щокроку повертає туди, де нижче,
        // тому збігає схилом до озера або до ями, де розливається ставком
        std::vector<RiverPoint> traceRiver(std::uint32_t seed, int regionX, int regionZ) {
            constexpr int ATTEMPTS = 6;
            constexpr int LOOK = 4;            // на скільки блоків уперед дивимося, куди схил
            constexpr int SPAWN_REACH = 80;    // біля спавну річок немає
            constexpr std::size_t SHORTEST = 24;

            // джерело б'є в найвищій із кількох випадкових точок
            Random random{chunkSeed(regionX, regionZ, seed + 7)};
            float x = 0.f;
            float z = 0.f;
            float lowest = RIVER_SPRING;
            bool found = false;
            for (int i = 0; i < ATTEMPTS; ++i) {
                const float tryX = (static_cast<float>(regionX) + random.unit()) * RIVER_REGION;
                const float tryZ = (static_cast<float>(regionZ) + random.unit()) * RIVER_REGION;
                const float land = landAt(seed, static_cast<int>(std::floor(tryX)), static_cast<int>(std::floor(tryZ)));
                if (land > lowest) {
                    x = tryX;
                    z = tryZ;
                    lowest = land;
                    found = true;
                }
            }
            if (!found) {
                return {};
            }

            float dirX = random.between(-1.f, 1.f);
            float dirZ = random.between(-1.f, 1.f);
            int water = std::numeric_limits<int>::max();
            std::vector<RiverPoint> river;
            for (int i = 0; i < RIVER_LENGTH; ++i) {
                const int blockX = static_cast<int>(std::floor(x));
                const int blockZ = static_cast<int>(std::floor(z));
                if (std::abs(blockX - SPAWN) < SPAWN_REACH && std::abs(blockZ - SPAWN) < SPAWN_REACH) {
                    return {};
                }
                const float land = landAt(seed, blockX, blockZ);
                if (land > lowest + 3.f) {
                    break;  // яму пройшли, далі лише вгору
                }
                lowest = std::min(lowest, land);

                // Вода лише спускається, щоразу на 2 блоки. Уступ в один блок не годиться:
                // там два джерела поруч зробили б третє, і річка розлилася б
                const int ground = naturalHeight(seed, blockX, blockZ);
                const int steps = std::max((ground - 1 - WATER_LEVEL) / 2, 0);
                water = std::min(water, WATER_LEVEL + steps * 2);
                const float grown = static_cast<float>(i) / RIVER_LENGTH;
                river.push_back({.x = x, .z = z, .radius = 1.5f + grown * 1.5f, .water = water});
                if (ground < WATER_LEVEL - 1) {
                    break;  // дотекла до озера
                }

                const float slopeX = landAt(seed, blockX + LOOK, blockZ) - land;
                const float slopeZ = landAt(seed, blockX, blockZ + LOOK) - land;
                const float bend = noise(seed + 6, blockX, blockZ, 4) - 0.5f;  // щоб річка звивалася
                // трохи пам'ятаємо старий напрямок, інакше річка смикалася б на кожному блоці
                const float nextX = dirX * 2.f - slopeX - dirZ * bend;
                const float nextZ = dirZ * 2.f - slopeZ + dirX * bend;
                const float length = std::sqrt(nextX * nextX + nextZ * nextZ);
                if (length < 0.01f) {
                    break;
                }
                dirX = nextX / length;
                dirZ = nextZ / length;
                x += dirX;
                z += dirZ;
            }
            if (river.size() < SHORTEST) {
                return {};
            }
            if (river.back().water > WATER_LEVEL) {
                river.back().radius = RIVER_POND;
            }
            return river;
        }

        // Точки річок, які дістають до цього чанка або до дерев біля нього.
        // Останню відповідь пам'ятаємо: surfaceHeight питає про той самий чанк багато разів.
        // У кожного потоку своя пам'ять, тож блокувати нічого не треба
        const std::vector<RiverPoint>& riversNear(std::uint32_t seed, int cx, int cz) {
            struct Memory {
                bool ready = false;
                std::uint32_t seed = 0;
                int cx = 0;
                int cz = 0;
                std::vector<RiverPoint> points;
            };
            thread_local Memory memory;
            if (memory.ready && memory.seed == seed && memory.cx == cx && memory.cz == cz) {
                return memory.points;
            }
            memory.ready = true;
            memory.seed = seed;
            memory.cx = cx;
            memory.cz = cz;
            memory.points.clear();

            // сусідній чанк, ще блок за ним і відстань, на яку річка змінює землю
            constexpr int NEAR_CHUNK = Chunk::SIZE + 2 + static_cast<int>(RIVER_POND) + RIVER_BANK;
            const int fromX = cx * Chunk::SIZE - NEAR_CHUNK;
            const int fromZ = cz * Chunk::SIZE - NEAR_CHUNK;
            const int toX = cx * Chunk::SIZE + Chunk::SIZE + NEAR_CHUNK;
            const int toZ = cz * Chunk::SIZE + Chunk::SIZE + NEAR_CHUNK;
            const auto regionOf = [](int block) {
                return static_cast<int>(std::floor(static_cast<float>(block) / RIVER_REGION));
            };
            for (int rx = regionOf(fromX - RIVER_LENGTH); rx <= regionOf(toX + RIVER_LENGTH); ++rx) {
                for (int rz = regionOf(fromZ - RIVER_LENGTH); rz <= regionOf(toZ + RIVER_LENGTH); ++rz) {
                    for (const auto& point : traceRiver(seed, rx, rz)) {
                        if (point.x >= static_cast<float>(fromX) && point.x <= static_cast<float>(toX) &&
                            point.z >= static_cast<float>(fromZ) && point.z <= static_cast<float>(toZ)) {
                            memory.points.push_back(point);
                        }
                    }
                }
            }
            return memory.points;
        }

        // Один стовпчик світу
        struct Column {
            int ground;     // y верхнього блока землі
            int water = 0;  // y верхнього блока стоячої води, 0 якщо тут сухо
            int fall = 0;   // до якого y згори падає вода, 0 якщо не падає
        };

        // Стовпчик без огляду на сусідів: земля, русло й береги
        Column roughColumn(std::uint32_t seed, int x, int z, const std::vector<RiverPoint>& rivers) {
            Column column{.ground = naturalHeight(seed, x, z)};

            const RiverPoint* nearest = nullptr;
            float distance = RIVER_BANK;  // від краю води, а не від середини річки
            for (const auto& point : rivers) {
                const float dx = static_cast<float>(x) + 0.5f - point.x;
                const float dz = static_cast<float>(z) + 0.5f - point.z;
                const float toWater = std::sqrt(dx * dx + dz * dz) - point.radius;
                if (toWater < distance) {
                    distance = toWater;
                    nearest = &point;
                }
            }
            if (nearest) {
                const int water = nearest->water;
                const bool aboveLakes = water > WATER_LEVEL;
                if (distance <= 0.f) {
                    column.water = water;
                    column.ground = aboveLakes ? water - 1 : std::min(column.ground, water - 1);
                    return column;
                }
                // що далі від води, то вищим може бути берег, тож виходить долина, а не прірва
                column.ground = std::min(column.ground, water + 1 + static_cast<int>(distance * 1.5f));
                if (aboveLakes) {  // а де земля нижча за річку, там насип
                    column.ground = std::max(column.ground, water - static_cast<int>(distance));
                }
            }
            if (column.ground < WATER_LEVEL) {
                column.water = WATER_LEVEL;
            }
            return column;
        }

        // Доводимо стовпчик до ладу, знаючи чотирьох сусідів: вода ніде не має витікати
        Column settle(Column column, const std::array<Column, 4>& sides) {
            int highest = 0;
            bool hasLower = false;
            for (const auto& side : sides) {
                highest = std::max(highest, side.water);
                hasLower = hasLower || (side.water != 0 && side.water < column.water);
            }
            if (column.water == 0) {
                column.ground = std::max(column.ground, highest);  // берег не нижчий за воду поруч
                return column;
            }
            if (highest > column.water) {
                column.fall = highest;  // сусідня вода вища, отже звідти сюди водоспад
            }
            if (column.water > WATER_LEVEL && !hasLower) {
                column.ground = column.water - 2;  // далеко від уступу річка глибша
            }
            return column;
        }

        Column columnAt(std::uint32_t seed, int x, int z, const std::vector<RiverPoint>& rivers) {
            return settle(roughColumn(seed, x, z, rivers),
                          {roughColumn(seed, x - 1, z, rivers), roughColumn(seed, x + 1, z, rivers),
                           roughColumn(seed, x, z - 1, rivers), roughColumn(seed, x, z + 1, rivers)});
        }

        // дерева, стовбури яких стоять у цьому чанку; крони можуть заходити до сусідів
        std::vector<Tree> treesOf(std::uint32_t seed, int cx, int cz, const std::vector<RiverPoint>& rivers) {
            constexpr int ATTEMPTS = 10;  // стільки дерев у найгустішому лісі, решта чанків має менше
            constexpr int GLADE = 12;     // біля спавну галявина, щоб ніхто не з'явився у стовбурі

            std::vector<Tree> trees;
            Random random{chunkSeed(cx, cz, seed + 3)};
            for (int i = 0; i < ATTEMPTS; ++i) {
                // числа беремо завжди однаково, навіть якщо дерево не приживеться
                const int x = cx * Chunk::SIZE + static_cast<int>(random.between(0.f, Chunk::SIZE));
                const int z = cz * Chunk::SIZE + static_cast<int>(random.between(0.f, Chunk::SIZE));
                const float luck = random.unit();
                const bool birch = random.unit() < 0.2f;
                const int height = static_cast<int>(random.between(4.f, 7.f)) + (birch ? 1 : 0);

                // ліс там, де шум великий; деінде зрідка стоїть одне дерево
                const float forest = std::max((noise(seed + 4, x, z, 5) - 0.5f) * 2.5f, 0.02f);
                const bool nearSpawn = std::abs(x - SPAWN) < GLADE && std::abs(z - SPAWN) < GLADE;
                const bool crowded = std::ranges::any_of(
                        trees, [&](const Tree& other) { return std::abs(other.x - x) < 3 && std::abs(other.z - z) < 3; });
                if (luck >= forest || nearSpawn || crowded) {
                    continue;
                }
                const auto column = columnAt(seed, x, z, rivers);
                const int top = column.ground;
                if (top > WATER_LEVEL + 1 && column.water == 0) {  // не на піску й не у воді
                    trees.push_back({.x = x,
                                     .y = top + 1,
                                     .z = z,
                                     .height = height,
                                     .log = birch ? blocks::BIRCH_LOG.hash : blocks::OAK_LOG.hash,
                                     .leaves = birch ? blocks::BIRCH_LEAVES.hash : blocks::OAK_LEAVES.hash});
                }
            }
            return trees;
        }
    }  // namespace

    int HillsGenerator::surfaceHeight(int x, int z) const {
        return columnAt(seed_, x, z, riversNear(seed_, x >> 4, z >> 4)).ground;
    }

    Chunk HillsGenerator::generate(int cx, int cz) const {
        const auto& rivers = riversNear(seed_, cx, cz);

        // чанк і смужка в один блок довкола: кожному стовпчику потрібні сусіди
        constexpr int WIDTH = Chunk::SIZE + 2;
        std::array<Column, WIDTH * WIDTH> rough{};
        const auto roughAt = [&](int x, int z) -> Column& {
            return rough[static_cast<std::size_t>((x + 1) * WIDTH + z + 1)];
        };
        for (int x = -1; x <= Chunk::SIZE; ++x) {
            for (int z = -1; z <= Chunk::SIZE; ++z) {
                roughAt(x, z) = roughColumn(seed_, cx * Chunk::SIZE + x, cz * Chunk::SIZE + z, rivers);
            }
        }

        Chunk chunk{airBlock()};
        for (int x = 0; x < Chunk::SIZE; ++x) {
            for (int z = 0; z < Chunk::SIZE; ++z) {
                const int worldX = cx * Chunk::SIZE + x;
                const int worldZ = cz * Chunk::SIZE + z;
                const auto column = settle(roughAt(x, z), {roughAt(x - 1, z), roughAt(x + 1, z),
                                                           roughAt(x, z - 1), roughAt(x, z + 1)});
                const int top = column.ground;
                const bool wet = column.water != 0;
                const bool beach = top <= WATER_LEVEL + 1;  // дно озера і берег
                const auto& ground = beach ? blocks::SAND : blocks::DIRT;
                const auto& surface = beach ? blocks::SAND : wet ? blocks::GRAVEL : blocks::GRASS;

                chunk.setBlock(x, 0, z, blocks::BEDROCK.hash);
                for (int y = 1; y < top - 3; ++y) {
                    chunk.setBlock(x, y, z, blocks::STONE.hash);
                }
                for (int y = top - 3; y < top; ++y) {
                    chunk.setBlock(x, y, z, ground.hash);
                }
                chunk.setBlock(x, top, z, surface.hash);
                if (!beach && !wet && hasShortGrass(seed_, worldX, worldZ)) {
                    chunk.setBlock(x, top + 1, z, blocks::SHORT_GRASS.hash);
                }
                for (int y = top + 1; y <= column.water; ++y) {
                    chunk.setBlock(x, y, z, blocks::WATER.hash);
                }
                // Водоспад одразу такий, яким його зробила б фізика води, тож їй тут нема чого міняти
                for (int y = column.water + 1; y < column.fall; ++y) {
                    chunk.setBlock(x, y, z, FALLING_WATER.hash);
                }
                if (column.fall != 0) {
                    chunk.setBlock(x, column.fall, z, SPILLING_WATER.hash);
                }
            }
        }
        placeOres(chunk, cx, cz, seed_, ORES);
        // крона сусіднього дерева може заходити до нас, тому проходимо і його чанк
        for (int dx = -1; dx <= 1; ++dx) {
            for (int dz = -1; dz <= 1; ++dz) {
                for (const auto& tree : treesOf(seed_, cx + dx, cz + dz, rivers)) {
                    placeTree(chunk, cx, cz, tree);
                }
            }
        }
        return chunk;
    }
}  // namespace gc::world
