#include "TerrainGenerator.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "OreGenerator.hpp"
#include "block/Blocks.hpp"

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
        return chunk;
    }
}  // namespace gc::world
