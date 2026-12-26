#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <vector>

namespace gc::world {
    // Біоми 1.16. Числа важливі: від них залежить, як шари карти діють одне на одного.
    // MUTATED (+128): рідкісний варіант звичайного біому
    enum class Biome : std::int16_t {
        NONE = -1,
        OCEAN = 0,
        PLAINS = 1,
        DESERT = 2,
        MOUNTAINS = 3,
        FOREST = 4,
        TAIGA = 5,
        SWAMP = 6,
        RIVER = 7,
        FROZEN_OCEAN = 10,
        FROZEN_RIVER = 11,
        SNOWY_TUNDRA = 12,
        SNOWY_MOUNTAINS = 13,
        MUSHROOM_FIELDS = 14,
        MUSHROOM_SHORE = 15,
        BEACH = 16,
        DESERT_HILLS = 17,
        WOODED_HILLS = 18,
        TAIGA_HILLS = 19,
        JUNGLE = 21,
        JUNGLE_HILLS = 22,
        JUNGLE_EDGE = 23,
        DEEP_OCEAN = 24,
        STONE_SHORE = 25,
        SNOWY_BEACH = 26,
        BIRCH_FOREST = 27,
        BIRCH_HILLS = 28,
        DARK_FOREST = 29,
        SNOWY_TAIGA = 30,
        SNOWY_TAIGA_HILLS = 31,
        GIANT_TAIGA = 32,
        GIANT_TAIGA_HILLS = 33,
        WOODED_MOUNTAINS = 34,
        SAVANNA = 35,
        SAVANNA_PLATEAU = 36,
        BADLANDS = 37,
        WOODED_BADLANDS = 38,
        BADLANDS_PLATEAU = 39,
        WARM_OCEAN = 44,
        LUKEWARM_OCEAN = 45,
        COLD_OCEAN = 46,
        DEEP_WARM_OCEAN = 47,
        DEEP_LUKEWARM_OCEAN = 48,
        DEEP_COLD_OCEAN = 49,
        DEEP_FROZEN_OCEAN = 50,
        MUTATED = 128,
        SUNFLOWER_PLAINS = 129,
        DESERT_LAKES = 130,
        GRAVELLY_MOUNTAINS = 131,
        FLOWER_FOREST = 132,
        TAIGA_MOUNTAINS = 133,
        SWAMP_HILLS = 134,
        ICE_SPIKES = 140,
        MODIFIED_JUNGLE = 149,
        MODIFIED_JUNGLE_EDGE = 151,
        TALL_BIRCH_FOREST = 155,
        TALL_BIRCH_HILLS = 156,
        DARK_FOREST_HILLS = 157,
        SNOWY_TAIGA_MOUNTAINS = 158,
        GIANT_SPRUCE_TAIGA = 160,
        GIANT_SPRUCE_HILLS = 161,
        MODIFIED_GRAVELLY_MOUNTAINS = 162,
        SHATTERED_SAVANNA = 163,
        SHATTERED_PLATEAU = 164,
        ERODED_BADLANDS = 165,
        MODIFIED_WOODED_BADLANDS = 166,
        MODIFIED_BADLANDS_PLATEAU = 167,
        BAMBOO_JUNGLE = 168,
        BAMBOO_HILLS = 169,
    };

    // як високо лежить біом і наскільки він горбистий
    struct Relief {
        float depth, scale;
    };
    Relief reliefOf(Biome biome);
    bool isOceanic(Biome biome);
    bool isBadlands(Biome biome);

    // прямокутник карти; клітинка біомів займає 4x4 блоки
    struct BiomeArea {
        int x, z, width, depth;
    };

    class BiomeGrid {
    public:
        explicit BiomeGrid(const BiomeArea& area)
            : area_{area}, cells_(static_cast<std::size_t>(area.width) * static_cast<std::size_t>(area.depth)) {}

        const BiomeArea& area() const {
            return area_;
        }
        // координати від кута прямокутника
        int& at(int x, int z) {
            return cells_[static_cast<std::size_t>(z * area_.width + x)];
        }
        int at(int x, int z) const {
            return cells_[static_cast<std::size_t>(z * area_.width + x)];
        }
        // координати у світі, у клітинках
        Biome biome(int x, int z) const {
            return static_cast<Biome>(at(x - area_.x, z - area_.z));
        }

    private:
        BiomeArea area_;
        std::vector<int> cells_;
    };

    // Карта біомів Java 1.16: ланцюжок шарів, кожен уточнює або збільшує вдвічі попередній.
    // За алгоритмом cubiomes, https://github.com/Cubitect/cubiomes (MIT, Copyright (c) 2020 Cubitect)
    class BiomeMap116 {
    public:
        explicit BiomeMap116(std::uint64_t seed);

        BiomeGrid load(const BiomeArea& area) const {
            return map_(area);
        }

    private:
        std::function<BiomeGrid(const BiomeArea&)> map_;
    };
}  // namespace gc::world
