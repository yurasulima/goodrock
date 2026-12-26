#include "TerrainGenerator.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "block/Blocks.hpp"
#include "OreGenerator.hpp"
namespace gc::world {
    namespace {
        constexpr std::uint32_t SEED = 111;
        constexpr int SPAWN = 8;  // центр рівного майданчика
        constexpr int SPAWN_HEIGHT = 15;
        constexpr int WATER_LEVEL = 13;  // y найвищого блока води

        // «випадкове» число від 0 до 1, завжди однакове для тієї самої точки
        float randomAt(int x, int z) {
            std::uint32_t h = SEED;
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
        float noise(int x, int z, int shift) {
            const int size = 1 << shift;
            const int nodeX = x >> shift;
            const int nodeZ = z >> shift;
            const float tx = smooth(static_cast<float>(x & (size - 1)) / static_cast<float>(size));
            const float tz = smooth(static_cast<float>(z & (size - 1)) / static_cast<float>(size));

            const float north = std::lerp(randomAt(nodeX, nodeZ), randomAt(nodeX + 1, nodeZ), tx);
            const float south = std::lerp(randomAt(nodeX, nodeZ + 1), randomAt(nodeX + 1, nodeZ + 1), tx);
            return std::lerp(north, south, tz);
        }
    }  // namespace

    int surfaceHeight(int x, int z) {
        const float hills = noise(x, z, 6);              // великі пагорби
        const float height = 8.f + hills * hills * 48.f  // квадрат: рівні долини, круті вершини
                             + noise(x, z, 4) * 8.f   // горбки
                             + noise(x, z, 3) * 2.f;  // дрібні нерівності

        // біля спавну рівно, далі плавно переходить у пагорби
        const float dx = static_cast<float>(x) - SPAWN;
        const float dz = static_cast<float>(z) - SPAWN;
        const float distance = std::sqrt(dx * dx + dz * dz);
        const float t = smooth(std::clamp((distance - 24.f) / 40.f, 0.f, 1.f));
        return static_cast<int>(std::lerp(static_cast<float>(SPAWN_HEIGHT), height, t));
    }

    Chunk generateChunk(int cx, int cz) {
        Chunk chunk{airBlock()};
        for (int x = 0; x < Chunk::SIZE; ++x) {
            for (int z = 0; z < Chunk::SIZE; ++z) {
                const int top = surfaceHeight(cx * Chunk::SIZE + x, cz * Chunk::SIZE + z);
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
                for (int y = top + 1; y <= WATER_LEVEL; ++y) {
                    chunk.setBlock(x, y, z, blocks::WATER.hash);
                }
            }
        }
        placeOres(chunk, cx, cz, SEED); 
        return chunk;
    }
}  // namespace gc::world
