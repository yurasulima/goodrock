#include <algorithm>
#include <cmath>
#include <cstdint>
#include <goodrock/Mod.hpp>
#include <memory>

using namespace goodrock;

namespace {
    // Світ поділений на квадрати 48x48 блоків, це 3x3 чанки. У кожному квадраті один острів,
    // і він не вилазить за край. Тому чанку досить знати лише свій квадрат
    constexpr int CELL = 48;
    constexpr int CELL_CHUNKS = CELL / 16;

    struct Island {
        int x, z;    // центр
        int y;       // верх, тут росте трава
        int radius;
    };

    // ділення з округленням униз: -1 / 3 має бути -1, а не 0
    int floorDivide(int value, int by) {
        return value >= 0 ? value / by : -((by - 1 - value) / by);
    }

    // перемішує біти: сусідні числа на вході дають зовсім різні на виході
    std::uint64_t mix(std::uint64_t value) {
        value = (value ^ (value >> 30)) * 0xBF58476D1CE4E5B9;
        value = (value ^ (value >> 27)) * 0x94D049BB133111EB;
        return value ^ (value >> 31);
    }

    class IslandsGenerator final : public Generator {
    public:
        IslandsGenerator(std::uint32_t seed, BlockId grass, BlockId dirt, BlockId stone)
            : seed_{seed}, grass_{grass}, dirt_{dirt}, stone_{stone} {}

        void generate(Chunk& chunk, int chunkX, int chunkZ) const override {
            const auto island = islandAt(floorDivide(chunkX, CELL_CHUNKS), floorDivide(chunkZ, CELL_CHUNKS));
            for (int x = 0; x < 16; ++x) {
                for (int z = 0; z < 16; ++z) {
                    const int depth = depthAt(island, chunkX * 16 + x, chunkZ * 16 + z);
                    if (depth == 0) {
                        continue;  // тут порожнеча
                    }
                    chunk.fill(x, z, island.y - depth, island.y, stone_);
                    chunk.fill(x, z, std::max(island.y - depth, island.y - 3), island.y, dirt_);
                    chunk.setBlock(x, island.y, z, grass_);
                }
            }
        }

        int surfaceHeight(int x, int z) const override {
            const auto island = islandAt(floorDivide(x, CELL), floorDivide(z, CELL));
            return depthAt(island, x, z) > 0 ? island.y : 0;
        }

        Position spawn() const override {
            const auto island = islandAt(0, 0);
            return {island.x, island.y + 1, island.z};
        }

    private:
        // острів у квадраті; той самий сід завжди дає той самий острів
        Island islandAt(int cellX, int cellZ) const {
            const auto place = static_cast<std::uint64_t>(static_cast<std::uint32_t>(cellX)) << 32 |
                               static_cast<std::uint32_t>(cellZ);
            std::uint64_t random = mix(place ^ mix(seed_ + 1ULL));
            // чергове випадкове число від from до to включно
            const auto next = [&random](int from, int to) {
                random = mix(random + 0x9E3779B97F4A7C15);
                return from + static_cast<int>(random % static_cast<std::uint64_t>(to - from + 1));
            };
            const int radius = next(8, 20);
            const int x = cellX * CELL + next(radius, CELL - 1 - radius);
            const int z = cellZ * CELL + next(radius, CELL - 1 - radius);
            return {.x = x, .z = z, .y = next(70, 90), .radius = radius};
        }

        // скільки блоків під травою: у центрі найбільше, до краю острів тоншає; 0, якщо острова тут немає
        static int depthAt(const Island& island, int x, int z) {
            const float distance = std::hypot(static_cast<float>(x - island.x), static_cast<float>(z - island.z));
            const float inside = static_cast<float>(island.radius) - distance;
            return inside > 0 ? 1 + static_cast<int>(inside * 0.8f) : 0;
        }

        std::uint32_t seed_;
        BlockId grass_;
        BlockId dirt_;
        BlockId stone_;
    };

    class IslandsMod final : public Mod {
    public:
        void onLoad(Registry& registry) override {
            const auto grass = registry.block("minecraft:grass_block");
            const auto dirt = registry.block("minecraft:dirt");
            const auto stone = registry.block("minecraft:stone");
            registry.addGenerator("islands", [=](std::uint32_t seed) {
                return std::make_unique<IslandsGenerator>(seed, grass, dirt, stone);
            });
        }
    };
}  // namespace

GOODROCK_MOD(IslandsMod)
