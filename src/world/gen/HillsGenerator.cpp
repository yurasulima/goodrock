#include "HillsGenerator.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "OreGenerator.hpp"
#include "Random.hpp"
#include "world/block/Blocks.hpp"

namespace gc::world {
    namespace {
        constexpr int SPAWN = 8;  // центр рівного майданчика
        constexpr int SPAWN_HEIGHT = 15;
        constexpr int WATER_LEVEL = 13;  // y найвищого блока води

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
    }  // namespace
    std::vector<Tree> HillsGenerator::treesOf(int cx, int cz) const {
        constexpr int ATTEMPTS = 10;  // стільки дерев у найгустішому лісі, решта чанків має менше
        constexpr int GLADE = 12;     // біля спавну галявина, щоб ніхто не з'явився у стовбурі

        std::vector<Tree> trees;
        Random random{chunkSeed(cx, cz, seed_ + 3)};
        for (int i = 0; i < ATTEMPTS; ++i) {
            // числа беремо завжди однаково, навіть якщо дерево не приживеться
            const int x = cx * Chunk::SIZE + static_cast<int>(random.between(0.f, Chunk::SIZE));
            const int z = cz * Chunk::SIZE + static_cast<int>(random.between(0.f, Chunk::SIZE));
            const float luck = random.unit();
            const bool birch = random.unit() < 0.2f;
            const int height = static_cast<int>(random.between(4.f, 7.f)) + (birch ? 1 : 0);

            // ліс там, де шум великий; деінде зрідка стоїть одне дерево
            const float forest = std::max((noise(seed_ + 4, x, z, 5) - 0.5f) * 2.5f, 0.02f);
            const bool nearSpawn = std::abs(x - SPAWN) < GLADE && std::abs(z - SPAWN) < GLADE;
            const bool crowded = std::ranges::any_of(
                    trees, [&](const Tree& other) { return std::abs(other.x - x) < 3 && std::abs(other.z - z) < 3; });
            if (luck >= forest || nearSpawn || crowded) {
                continue;
            }
            const int top = surfaceHeight(x, z);
            if (top > WATER_LEVEL + 1) {  // не на піску й не під водою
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
    int HillsGenerator::surfaceHeight(int x, int z) const {
        const float hills = noise(seed_, x, z, 6);              // великі пагорби
        const float height = 8.f + hills * hills * 48.f  // квадрат: рівні долини, круті вершини
                             + noise(seed_, x, z, 4) * 8.f   // горбки
                             + noise(seed_, x, z, 3) * 2.f;  // дрібні нерівності

        // біля спавну рівно, далі плавно переходить у пагорби
        const float dx = static_cast<float>(x) - SPAWN;
        const float dz = static_cast<float>(z) - SPAWN;
        const float distance = std::sqrt(dx * dx + dz * dz);
        const float t = smooth(std::clamp((distance - 24.f) / 40.f, 0.f, 1.f));
        return static_cast<int>(std::lerp(static_cast<float>(SPAWN_HEIGHT), height, t));
    }

    Chunk HillsGenerator::generate(int cx, int cz) const {
        Chunk chunk{airBlock()};
        for (int x = 0; x < Chunk::SIZE; ++x) {
            for (int z = 0; z < Chunk::SIZE; ++z) {
                const int worldX = cx * Chunk::SIZE + x;
                const int worldZ = cz * Chunk::SIZE + z;
                const int top = surfaceHeight(worldX, worldZ);
                const bool beach = top <= WATER_LEVEL + 1;  // дно і берег
                const auto& ground = beach ? blocks::SAND : blocks::DIRT;
                const auto& surface = beach ? blocks::SAND : blocks::GRASS;

                chunk.setBlock(x, 0, z, blocks::BEDROCK.hash);
                for (int y = 1; y < top - 3; ++y) {
                    chunk.setBlock(x, y, z, blocks::STONE.hash);
                }
                for (int y = top - 3; y < top; ++y) {
                    chunk.setBlock(x, y, z, ground.hash);
                }
                chunk.setBlock(x, top, z, surface.hash);
                if (!beach && hasShortGrass(seed_, worldX, worldZ)) {
                    chunk.setBlock(x, top + 1, z, blocks::SHORT_GRASS.hash);
                }
                for (int y = top + 1; y <= WATER_LEVEL; ++y) {
                    chunk.setBlock(x, y, z, blocks::WATER.hash);
                }
            }
        }
        placeOres(chunk, cx, cz, seed_, ORES);
        // крона сусіднього дерева може заходити до нас, тому проходимо і його чанк
        for (int dx = -1; dx <= 1; ++dx) {
            for (int dz = -1; dz <= 1; ++dz) {
                for (const auto& tree : treesOf(cx + dx, cz + dz)) {
                    placeTree(chunk, cx, cz, tree);
                }
            }
        }
        return chunk;
    }
}  // namespace gc::world
