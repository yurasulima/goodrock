#include "OreGenerator.hpp"

#include <algorithm>
#include <cmath>
#include "Random.hpp"
namespace gc::world {
    namespace {



        // куля з руди; координати відносно нашого чанка, тому можуть бути й поза ним
        void placeBall(Chunk& chunk, const Ore& ore, float x, float y, float z, float radius) {
            if (x + radius < 0.f || x - radius >= Chunk::SIZE || z + radius < 0.f || z - radius >= Chunk::SIZE) {
                return;
            }
            const auto first = [radius](float center) { return static_cast<int>(std::floor(center - radius)); };
            const auto last = [radius](float center) { return static_cast<int>(std::floor(center + radius)); };
            // лише та частина кулі, що всередині чанка
            for (int bx = std::max(first(x), 0); bx <= std::min(last(x), Chunk::SIZE - 1); ++bx) {
                for (int bz = std::max(first(z), 0); bz <= std::min(last(z), Chunk::SIZE - 1); ++bz) {
                    for (int by = first(y); by <= last(y); ++by) {
                        const float dx = static_cast<float>(bx) + 0.5f - x;
                        const float dy = static_cast<float>(by) + 0.5f - y;
                        const float dz = static_cast<float>(bz) + 0.5f - z;
                        const bool inside = dx * dx + dy * dy + dz * dz < radius * radius;
                        if (!inside || !Chunk::insideHeight(by)) {
                            continue;
                        }
                        const auto old = chunk.getBlock(bx, by, bz);
                        if (old == blocks::STONE.hash) {
                            chunk.setBlock(bx, by, bz, ore.block.hash);
                        } else if (old == blocks::DEEPSLATE.hash) {
                            chunk.setBlock(bx, by, bz, ore.deepBlock.hash);
                        }
                    }
                }
            }
        }

        // Жила: ряд куль уздовж короткого відрізка, посередині товстіші, до країв тонші.
        // originX, originZ: де відносно нашого чанка кут того чанка, якому жила належить
        void placeVein(Chunk& chunk, const Ore& ore, Random& random, int originX, int originZ) {
            const auto size = static_cast<float>(ore.size);
            const float half = size / 8.f;  // половина довжини відрізка
            const float x = static_cast<float>(originX) + random.between(0.f, Chunk::SIZE);
            const float y = random.between(static_cast<float>(ore.minY), static_cast<float>(ore.maxY));
            const float z = static_cast<float>(originZ) + random.between(0.f, Chunk::SIZE);
            const float dx = random.between(-half, half);
            const float dy = random.between(-2.f, 2.f);
            const float dz = random.between(-half, half);

            for (int i = 0; i < ore.size; ++i) {
                const float t = static_cast<float>(i) / size * 2.f - 1.f;  // від -1 до 1 уздовж відрізка
                const float thickness = 1.f + (1.f - t * t);
                const float radius = 0.5f + thickness * random.unit() * size / 32.f;
                placeBall(chunk, ore, x + dx * t, y + dy * t, z + dz * t, radius);
            }
        }
    }  // namespace

    void placeOres(Chunk& chunk, int cx, int cz, std::uint32_t seed, std::span<const Ore> ores) {
        // жила від сусіда може заходити до нас, тому проходимо і його жили теж
        for (int dx = -1; dx <= 1; ++dx) {
            for (int dz = -1; dz <= 1; ++dz) {
                Random random{chunkSeed(cx + dx, cz + dz, seed)};
                for (const auto& ore : ores) {
                    for (int i = 0; i < ore.veins; ++i) {
                        placeVein(chunk, ore, random, dx * Chunk::SIZE, dz * Chunk::SIZE);
                    }
                }
            }
        }
    }
}  // namespace gc::world
