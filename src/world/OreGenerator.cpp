#include "OreGenerator.hpp"

#include <algorithm>
#include <cmath>

#include "block/Blocks.hpp"

namespace gc::world {
    namespace {
        struct Ore {
            BlockId block;
            int veins;  // скільки жил пробуємо покласти на чанк; ті, що поза каменем, пропадуть
            int size;   // приблизно стільки блоків у жилі, щонайбільше 32
            int minY, maxY;
        };

        constexpr Ore ORES[]{
                {.block = blocks::COAL_ORE, .veins = 24, .size = 17, .minY = 1, .maxY = 64},
                {.block = blocks::IRON_ORE, .veins = 16, .size = 9, .minY = 1, .maxY = 48},
        };

        // Послідовність «випадкових» чисел: той самий початок завжди дає ті самі числа.
        // Своя, бо числа зі std::uniform_int_distribution у різних компіляторів різні
        class Random {
        public:
            explicit Random(std::uint64_t seed) : state_{seed} {}

            // від 0 до 1, без самої одиниці
            float unit() {
                return static_cast<float>(next() >> 40) / 16777216.f;
            }
            float between(float from, float to) {
                return from + unit() * (to - from);
            }

        private:
            // алгоритм splitmix64
            std::uint64_t next() {
                state_ += 0x9e3779b97f4a7c15ull;
                std::uint64_t z = state_;
                z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
                z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
                return z ^ (z >> 31);
            }

            std::uint64_t state_;
        };

        std::uint64_t chunkSeed(int cx, int cz, std::uint32_t seed) {
            return static_cast<std::uint64_t>(static_cast<std::uint32_t>(cx)) * 0x9e3779b185ebca87ull ^
                   static_cast<std::uint64_t>(static_cast<std::uint32_t>(cz)) * 0xc2b2ae3d27d4eb4full ^ seed;
        }

        // куля з руди; координати відносно нашого чанка, тому можуть бути й поза ним
        void placeBall(Chunk& chunk, std::int32_t block, float x, float y, float z, float radius) {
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
                        if (inside && Chunk::insideHeight(by) && chunk.getBlock(bx, by, bz) == blocks::STONE.hash) {
                            chunk.setBlock(bx, by, bz, block);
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
                placeBall(chunk, ore.block.hash, x + dx * t, y + dy * t, z + dz * t, radius);
            }
        }
    }  // namespace

    void placeOres(Chunk& chunk, int cx, int cz, std::uint32_t seed) {
        // жила від сусіда може заходити до нас, тому проходимо і його жили теж
        for (int dx = -1; dx <= 1; ++dx) {
            for (int dz = -1; dz <= 1; ++dz) {
                Random random{chunkSeed(cx + dx, cz + dz, seed)};
                for (const auto& ore : ORES) {
                    for (int i = 0; i < ore.veins; ++i) {
                        placeVein(chunk, ore, random, dx * Chunk::SIZE, dz * Chunk::SIZE);
                    }
                }
            }
        }
    }
}  // namespace gc::world