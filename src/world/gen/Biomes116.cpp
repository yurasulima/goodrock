#include "Biomes116.hpp"

#include <algorithm>
#include <array>
#include <memory>
#include <utility>

#include "Noise.hpp"

namespace gc::world {
    namespace {
        using enum Biome;

        // у перших шарах замість біомів лише клімат; 0 це океан
        constexpr int SEA = 0;
        constexpr int WARM = 1;
        constexpr int LUSH = 2;
        constexpr int COLD = 3;
        constexpr int FREEZING = 4;
        constexpr int RARE = 0xf00;  // прапорець: тут буде рідкісний біом

        constexpr int id(Biome biome) {
            return static_cast<int>(biome);
        }

        std::uint64_t step(std::uint64_t state, std::uint64_t salt) {
            return state * (state * 6364136223846793005ull + 1442695040888963407ull) + salt;
        }

        // випадкові числа однієї клітинки одного шару
        class CellRandom {
        public:
            CellRandom(std::uint64_t salt, int x, int z) : salt_{salt}, state_{step(salt, 0)} {
                const auto wideX = static_cast<std::uint64_t>(static_cast<std::int64_t>(x));
                const auto wideZ = static_cast<std::uint64_t>(static_cast<std::int64_t>(z));
                state_ = step(step(step(state_ + wideX, wideZ), wideX), wideZ);
            }

            int next(int bound) {
                const auto value = static_cast<int>((static_cast<std::int64_t>(state_) >> 24) % bound);
                state_ = step(state_, salt_);
                return value < 0 ? value + bound : value;
            }
            template <std::size_t Count>
            Biome pick(const std::array<Biome, Count>& biomes) {
                return biomes[static_cast<std::size_t>(next(static_cast<int>(Count)))];
            }

        private:
            std::uint64_t salt_;
            std::uint64_t state_;
        };

        // сід шару: з сіду світу й номера, який має кожен шар
        std::uint64_t layerSalt(std::uint64_t worldSeed, std::uint64_t number) {
            const auto mixed = step(step(step(number, number), number), number);
            return step(step(step(worldSeed, mixed), mixed), mixed);
        }

        using Source = std::function<BiomeGrid(const BiomeArea&)>;

        BiomeArea grown(const BiomeArea& area, int by) {
            return {area.x - by, area.z - by, area.width + 2 * by, area.depth + 2 * by};
        }

        // шар, де клітинка залежить лише від себе: change(значення, x, z)
        template <class Change>
        Source eachCell(Source parent, Change change) {
            return [parent = std::move(parent), change](const BiomeArea& area) {
                auto grid = parent(area);
                for (int z = 0; z < area.depth; ++z) {
                    for (int x = 0; x < area.width; ++x) {
                        grid.at(x, z) = change(grid.at(x, z), area.x + x, area.z + z);
                    }
                }
                return grid;
            };
        }

        // клітинка та її сусіди
        struct Around {
            int center, north, south, west, east;

            template <class Test>
            bool any(Test test) const {
                return test(north) || test(south) || test(west) || test(east);
            }
            template <class Test>
            bool all(Test test) const {
                return test(north) && test(south) && test(west) && test(east);
            }
            bool touches(int value) const {
                return any([value](int other) { return other == value; });
            }
            bool touches(Biome biome) const {
                return touches(id(biome));
            }
        };

        // шар, де клітинка залежить від чотирьох сусідів: change(Around, x, z)
        template <class Change>
        Source withSides(Source parent, Change change) {
            return [parent = std::move(parent), change](const BiomeArea& area) {
                const auto wide = parent(grown(area, 1));
                BiomeGrid grid{area};
                for (int z = 0; z < area.depth; ++z) {
                    for (int x = 0; x < area.width; ++x) {
                        const Around around{.center = wide.at(x + 1, z + 1),
                                            .north = wide.at(x + 1, z),
                                            .south = wide.at(x + 1, z + 2),
                                            .west = wide.at(x, z + 1),
                                            .east = wide.at(x + 2, z + 1)};
                        grid.at(x, z) = change(around, area.x + x, area.z + z);
                    }
                }
                return grid;
            };
        }

        // те саме, але сусіди по кутах: change(центр, {кути}, x, z)
        using Corners = std::array<int, 4>;
        template <class Change>
        Source withCorners(Source parent, Change change) {
            return [parent = std::move(parent), change](const BiomeArea& area) {
                const auto wide = parent(grown(area, 1));
                BiomeGrid grid{area};
                for (int z = 0; z < area.depth; ++z) {
                    for (int x = 0; x < area.width; ++x) {
                        const Corners corners{wide.at(x, z), wide.at(x + 2, z), wide.at(x, z + 2), wide.at(x + 2, z + 2)};
                        grid.at(x, z) = change(wide.at(x + 1, z + 1), corners, area.x + x, area.z + z);
                    }
                }
                return grid;
            };
        }

        // найчастіше з чотирьох значень, а якщо такого немає, випадкове
        int mostCommon(CellRandom& random, int a, int b, int c, int d) {
            const int likeA = (a == b) + (a == c) + (a == d);
            const int likeB = (b == c) + (b == d);
            const int likeC = c == d;
            if (likeA > likeB && likeA > likeC) {
                return a;
            }
            if (likeB > likeA) {
                return b;
            }
            if (likeC > likeA) {
                return c;
            }
            return std::array{a, b, c, d}[static_cast<std::size_t>(random.next(4))];
        }

        // збільшує карту вдвічі; fuzzy: краї зовсім випадкові
        Source zoom(std::uint64_t salt, Source parent, bool fuzzy = false) {
            return [salt, parent = std::move(parent), fuzzy](const BiomeArea& area) {
                const BiomeArea half{area.x >> 1, area.z >> 1, ((area.x + area.width) >> 1) - (area.x >> 1) + 2,
                                      ((area.z + area.depth) >> 1) - (area.z >> 1) + 2};
                const auto coarse = parent(half);
                BiomeGrid grid{area};
                const auto put = [&](int x, int z, int value) {
                    x -= area.x;
                    z -= area.z;
                    if (x >= 0 && x < area.width && z >= 0 && z < area.depth) {
                        grid.at(x, z) = value;
                    }
                };
                for (int j = 0; j + 1 < half.depth; ++j) {
                    for (int i = 0; i + 1 < half.width; ++i) {
                        const int a = coarse.at(i, j);
                        const int right = coarse.at(i + 1, j);
                        const int below = coarse.at(i, j + 1);
                        const int across = coarse.at(i + 1, j + 1);
                        const int x = (half.x + i) * 2;
                        const int z = (half.z + j) * 2;
                        CellRandom random{salt, x, z};
                        put(x, z, a);
                        put(x, z + 1, random.next(2) == 0 ? a : below);
                        put(x + 1, z, random.next(2) == 0 ? a : right);
                        put(x + 1, z + 1,
                            fuzzy ? std::array{a, right, below, across}[static_cast<std::size_t>(random.next(4))]
                                  : mostCommon(random, a, right, below, across));
                    }
                }
                return grid;
            };
        }

        // суходіл нерівно росте в океан, а океан трохи відкушує суходіл
        Source growLand(std::uint64_t salt, Source parent) {
            return withCorners(std::move(parent), [salt](int center, const Corners& corners, int x, int z) {
                const bool nearSea = std::ranges::contains(corners, SEA);
                const bool nearLand = std::ranges::any_of(corners, [](int corner) { return corner != SEA; });
                CellRandom random{salt, x, z};
                if (center == SEA && nearLand) {
                    int chosen = WARM;
                    int seen = 0;
                    for (const int corner : corners) {
                        if (corner != SEA && random.next(++seen) == 0) {
                            chosen = corner;
                        }
                    }
                    return random.next(3) == 0 || chosen == FREEZING ? chosen : SEA;
                }
                if (center != SEA && center != FREEZING && nearSea) {
                    return random.next(5) == 0 ? SEA : center;
                }
                return center;
            });
        }

        // --- які біоми схожі ---

        Biome categoryOf(int biome) {
            switch (static_cast<Biome>(biome)) {
                case BEACH:
                case SNOWY_BEACH:
                    return BEACH;
                case DESERT:
                case DESERT_HILLS:
                case DESERT_LAKES:
                    return DESERT;
                case MOUNTAINS:
                case WOODED_MOUNTAINS:
                case GRAVELLY_MOUNTAINS:
                case MODIFIED_GRAVELLY_MOUNTAINS:
                    return MOUNTAINS;
                case FOREST:
                case WOODED_HILLS:
                case BIRCH_FOREST:
                case BIRCH_HILLS:
                case DARK_FOREST:
                case FLOWER_FOREST:
                case TALL_BIRCH_FOREST:
                case TALL_BIRCH_HILLS:
                case DARK_FOREST_HILLS:
                    return FOREST;
                case SNOWY_TUNDRA:
                case SNOWY_MOUNTAINS:
                case ICE_SPIKES:
                    return SNOWY_TUNDRA;
                case JUNGLE:
                case JUNGLE_HILLS:
                case JUNGLE_EDGE:
                case MODIFIED_JUNGLE:
                case MODIFIED_JUNGLE_EDGE:
                case BAMBOO_JUNGLE:
                case BAMBOO_HILLS:
                    return JUNGLE;
                case BADLANDS:
                case ERODED_BADLANDS:
                case MODIFIED_WOODED_BADLANDS:
                case MODIFIED_BADLANDS_PLATEAU:
                    return BADLANDS;
                case WOODED_BADLANDS:
                case BADLANDS_PLATEAU:
                    return BADLANDS_PLATEAU;
                case MUSHROOM_FIELDS:
                case MUSHROOM_SHORE:
                    return MUSHROOM_FIELDS;
                case PLAINS:
                case SUNFLOWER_PLAINS:
                    return PLAINS;
                case RIVER:
                case FROZEN_RIVER:
                    return RIVER;
                case SAVANNA:
                case SAVANNA_PLATEAU:
                case SHATTERED_SAVANNA:
                case SHATTERED_PLATEAU:
                    return SAVANNA;
                case SWAMP:
                case SWAMP_HILLS:
                    return SWAMP;
                case TAIGA:
                case TAIGA_HILLS:
                case SNOWY_TAIGA:
                case SNOWY_TAIGA_HILLS:
                case GIANT_TAIGA:
                case GIANT_TAIGA_HILLS:
                case TAIGA_MOUNTAINS:
                case SNOWY_TAIGA_MOUNTAINS:
                case GIANT_SPRUCE_TAIGA:
                case GIANT_SPRUCE_HILLS:
                    return TAIGA;
                default:
                    return isOceanic(static_cast<Biome>(biome)) ? OCEAN : static_cast<Biome>(biome);
            }
        }

        bool similar(int a, int b) {
            return a == b || categoryOf(a) == categoryOf(b);
        }

        bool oceanic(int biome) {
            return isOceanic(static_cast<Biome>(biome));
        }

        bool deepOcean(int biome) {
            return biome == id(DEEP_OCEAN) || (biome >= id(DEEP_WARM_OCEAN) && biome <= id(DEEP_FROZEN_OCEAN));
        }

        bool snowy(int biome) {
            return std::ranges::contains(std::array{FROZEN_RIVER, SNOWY_TUNDRA, SNOWY_MOUNTAINS, SNOWY_BEACH, SNOWY_TAIGA,
                                                    SNOWY_TAIGA_HILLS, ICE_SPIKES, SNOWY_TAIGA_MOUNTAINS, FROZEN_OCEAN},
                                         static_cast<Biome>(biome));
        }

        // рідкісний варіант біому; NONE, якщо його немає
        int mutated(int biome) {
            constexpr std::array HAVE{PLAINS,       DESERT,      MOUNTAINS,   FOREST,           TAIGA,
                                      SWAMP,        SNOWY_TUNDRA, JUNGLE,     JUNGLE_EDGE,      BIRCH_FOREST,
                                      BIRCH_HILLS,  DARK_FOREST, SNOWY_TAIGA, GIANT_TAIGA,      GIANT_TAIGA_HILLS,
                                      SAVANNA,      SAVANNA_PLATEAU, BADLANDS, WOODED_MOUNTAINS, WOODED_BADLANDS,
                                      BADLANDS_PLATEAU};
            return std::ranges::contains(HAVE, static_cast<Biome>(biome)) ? biome + id(MUTATED) : id(NONE);
        }

        // --- шари ---

        Source continents(std::uint64_t salt) {
            return [salt](const BiomeArea& area) {
                BiomeGrid grid{area};
                for (int z = 0; z < area.depth; ++z) {
                    for (int x = 0; x < area.width; ++x) {
                        const bool center = area.x + x == 0 && area.z + z == 0;  // біля початку координат завжди суходіл
                        const bool land = center || CellRandom{salt, area.x + x, area.z + z}.next(10) == 0;
                        grid.at(x, z) = land ? WARM : SEA;
                    }
                }
                return grid;
            };
        }

        // острови посеред суцільного океану
        Source islands(std::uint64_t salt, Source parent) {
            return withSides(std::move(parent), [salt](const Around& around, int x, int z) {
                const bool openSea = around.center == SEA && around.all([](int other) { return other == SEA; });
                return openSea && CellRandom{salt, x, z}.next(2) == 0 ? WARM : around.center;
            });
        }

        Source climates(std::uint64_t salt, Source parent) {
            return eachCell(std::move(parent), [salt](int value, int x, int z) {
                if (value == SEA) {
                    return SEA;
                }
                const int number = CellRandom{salt, x, z}.next(6);
                return number == 0 ? FREEZING : number == 1 ? COLD : WARM;
            });
        }

        // між спекою й холодом має бути щось помірне
        Source coolEdges(Source parent) {
            return withSides(std::move(parent), [](const Around& around, int, int) {
                const bool nearCold = around.touches(COLD) || around.touches(FREEZING);
                return around.center == WARM && nearCold ? LUSH : around.center;
            });
        }
        Source warmEdges(Source parent) {
            return withSides(std::move(parent), [](const Around& around, int, int) {
                const bool nearWarm = around.touches(WARM) || around.touches(LUSH);
                return around.center == FREEZING && nearWarm ? COLD : around.center;
            });
        }

        Source rareClimates(std::uint64_t salt, Source parent) {
            return eachCell(std::move(parent), [salt](int value, int x, int z) {
                CellRandom random{salt, x, z};
                if (value == SEA || random.next(13) != 0) {
                    return value;
                }
                return value | ((1 + random.next(15)) << 8 & RARE);
            });
        }

        Source mushrooms(std::uint64_t salt, Source parent) {
            return withCorners(std::move(parent), [salt](int center, const Corners& corners, int x, int z) {
                const bool openSea =
                        center == SEA && std::ranges::all_of(corners, [](int corner) { return corner == SEA; });
                return openSea && CellRandom{salt, x, z}.next(100) == 0 ? id(MUSHROOM_FIELDS) : center;
            });
        }

        Source deepOceans(Source parent) {
            return withSides(std::move(parent), [](const Around& around, int, int) {
                const bool openSea = around.center == SEA && around.all([](int other) { return other == SEA; });
                return openSea ? id(DEEP_OCEAN) : around.center;
            });
        }

        // клімат стає справжнім біомом
        Source chooseBiomes(std::uint64_t salt, Source parent) {
            return eachCell(std::move(parent), [salt](int value, int x, int z) {
                const bool rare = (value & RARE) != 0;
                const int climate = value & ~RARE;
                if (oceanic(climate) || climate == id(MUSHROOM_FIELDS)) {
                    return climate;
                }
                CellRandom random{salt, x, z};
                switch (climate) {
                    case WARM:
                        if (rare) {
                            return id(random.next(3) == 0 ? BADLANDS_PLATEAU : WOODED_BADLANDS);
                        }
                        return id(random.pick(std::array{DESERT, DESERT, DESERT, SAVANNA, SAVANNA, PLAINS}));
                    case LUSH:
                        return id(rare ? JUNGLE
                                       : random.pick(std::array{FOREST, DARK_FOREST, MOUNTAINS, PLAINS, BIRCH_FOREST, SWAMP}));
                    case COLD:
                        return id(rare ? GIANT_TAIGA : random.pick(std::array{FOREST, MOUNTAINS, TAIGA, PLAINS}));
                    default:
                        return id(random.pick(std::array{SNOWY_TUNDRA, SNOWY_TUNDRA, SNOWY_TUNDRA, SNOWY_TAIGA}));
                }
            });
        }

        Source bamboo(std::uint64_t salt, Source parent) {
            return eachCell(std::move(parent), [salt](int value, int x, int z) {
                const bool changes = value == id(JUNGLE) && CellRandom{salt, x, z}.next(10) == 0;
                return changes ? id(BAMBOO_JUNGLE) : value;
            });
        }

        // біоми, що не можуть стояти поруч
        Source biomeEdges(Source parent) {
            return withSides(std::move(parent), [](const Around& around, int, int) {
                const auto same = [&around](int other) { return similar(other, around.center); };
                switch (static_cast<Biome>(around.center)) {
                    case WOODED_BADLANDS:
                    case BADLANDS_PLATEAU:
                        return around.all(same) ? around.center : id(BADLANDS);
                    case GIANT_TAIGA:
                        return around.all(same) ? around.center : id(TAIGA);
                    case DESERT:
                        return around.touches(SNOWY_TUNDRA) ? id(WOODED_MOUNTAINS) : around.center;
                    case SWAMP:
                        if (around.touches(DESERT) || around.touches(SNOWY_TAIGA) || around.touches(SNOWY_TUNDRA)) {
                            return id(PLAINS);
                        }
                        return around.touches(JUNGLE) || around.touches(BAMBOO_JUNGLE) ? id(JUNGLE_EDGE) : around.center;
                    default:
                        return around.center;
                }
            });
        }

        // великі випадкові числа, з меж між якими вийдуть річки
        Source riverSeeds(std::uint64_t salt, Source parent) {
            return eachCell(std::move(parent), [salt](int value, int x, int z) {
                return value == SEA ? SEA : CellRandom{salt, x, z}.next(299999) + 2;
            });
        }

        int hillsOf(int biome, CellRandom& random) {
            switch (static_cast<Biome>(biome)) {
                case DESERT:
                    return id(DESERT_HILLS);
                case FOREST:
                    return id(WOODED_HILLS);
                case BIRCH_FOREST:
                    return id(BIRCH_HILLS);
                case DARK_FOREST:
                    return id(PLAINS);
                case TAIGA:
                    return id(TAIGA_HILLS);
                case GIANT_TAIGA:
                    return id(GIANT_TAIGA_HILLS);
                case SNOWY_TAIGA:
                    return id(SNOWY_TAIGA_HILLS);
                case PLAINS:
                    return id(random.next(3) == 0 ? WOODED_HILLS : FOREST);
                case SNOWY_TUNDRA:
                    return id(SNOWY_MOUNTAINS);
                case JUNGLE:
                    return id(JUNGLE_HILLS);
                case BAMBOO_JUNGLE:
                    return id(BAMBOO_HILLS);
                case OCEAN:
                    return id(DEEP_OCEAN);
                case MOUNTAINS:
                    return id(WOODED_MOUNTAINS);
                case SAVANNA:
                    return id(SAVANNA_PLATEAU);
                default:
                    break;
            }
            if (similar(biome, id(WOODED_BADLANDS))) {
                return id(BADLANDS);
            }
            if (deepOcean(biome) && random.next(3) == 0) {
                return id(random.next(2) == 0 ? PLAINS : FOREST);
            }
            return biome;
        }

        // пагорби всередині біомів і рідкісні варіанти; де саме, підказує карта річок
        Source hills(std::uint64_t salt, Source biomes, Source rivers) {
            return [salt, biomes = std::move(biomes), rivers = std::move(rivers)](const BiomeArea& area) {
                const auto wide = biomes(grown(area, 1));
                const auto river = rivers(area);
                BiomeGrid grid{area};
                for (int z = 0; z < area.depth; ++z) {
                    for (int x = 0; x < area.width; ++x) {
                        const int biome = wide.at(x + 1, z + 1);
                        const int number = river.at(x, z);
                        const int kind = (number - 2) % 29;
                        int& result = grid.at(x, z);
                        result = biome;
                        if (kind == 1 && number >= 2 && biome != id(OCEAN)) {
                            if (const int rare = mutated(biome); rare > 0) {
                                result = rare;
                            }
                            continue;
                        }
                        CellRandom random{salt, area.x + x, area.z + z};
                        if (random.next(3) != 0 && kind != 0) {
                            continue;
                        }
                        int hill = hillsOf(biome, random);
                        if (kind == 0 && hill != biome) {
                            const int rare = mutated(hill);
                            hill = rare < 0 ? biome : rare;
                        }
                        if (hill != biome) {
                            const int same = similar(wide.at(x + 1, z), biome) + similar(wide.at(x + 2, z + 1), biome) +
                                             similar(wide.at(x, z + 1), biome) + similar(wide.at(x + 1, z + 2), biome);
                            result = same >= 3 ? hill : biome;
                        }
                    }
                }
                return grid;
            };
        }

        Source sunflowers(std::uint64_t salt, Source parent) {
            return eachCell(std::move(parent), [salt](int value, int x, int z) {
                const bool changes = value == id(PLAINS) && CellRandom{salt, x, z}.next(57) == 0;
                return changes ? id(SUNFLOWER_PLAINS) : value;
            });
        }

        Source shores(Source parent) {
            return withSides(std::move(parent), [](const Around& around, int, int) {
                const int biome = around.center;
                const bool nearSea = around.any(oceanic);
                if (biome == id(MUSHROOM_FIELDS)) {
                    return around.touches(OCEAN) ? id(MUSHROOM_SHORE) : biome;
                }
                if (categoryOf(biome) == JUNGLE) {
                    const bool fits = around.all([](int other) {
                        return categoryOf(other) == JUNGLE || other == id(FOREST) || other == id(TAIGA) || oceanic(other);
                    });
                    return !fits ? id(JUNGLE_EDGE) : nearSea ? id(BEACH) : biome;
                }
                if (biome == id(MOUNTAINS) || biome == id(WOODED_MOUNTAINS)) {
                    return nearSea ? id(STONE_SHORE) : biome;
                }
                if (snowy(biome)) {
                    return nearSea && !oceanic(biome) ? id(SNOWY_BEACH) : biome;
                }
                if (biome == id(BADLANDS) || biome == id(WOODED_BADLANDS)) {
                    const bool inside = around.all([](int other) { return isBadlands(static_cast<Biome>(other)); });
                    return nearSea || inside ? biome : id(DESERT);
                }
                if (biome != id(OCEAN) && biome != id(DEEP_OCEAN) && biome != id(RIVER) && biome != id(SWAMP)) {
                    return nearSea ? id(BEACH) : biome;
                }
                return biome;
            });
        }

        Source smooth(std::uint64_t salt, Source parent) {
            return withSides(std::move(parent), [salt](const Around& around, int x, int z) {
                const bool alongX = around.west == around.east;
                const bool alongZ = around.north == around.south;
                if (alongX && alongZ) {
                    return CellRandom{salt, x, z}.next(2) == 0 ? around.west : around.north;
                }
                return alongX ? around.west : alongZ ? around.north : around.center;
            });
        }

        // річка там, де числа сусідів різні
        Source findRivers(Source parent) {
            return withSides(std::move(parent), [](const Around& around, int, int) {
                const auto reduce = [](int value) { return value >= 2 ? 2 + (value & 1) : value; };
                const int center = reduce(around.center);
                const bool same = around.all([&](int other) { return reduce(other) == center; });
                return id(same ? NONE : RIVER);
            });
        }

        Source addRivers(Source biomes, Source rivers) {
            return [biomes = std::move(biomes), rivers = std::move(rivers)](const BiomeArea& area) {
                auto grid = biomes(area);
                const auto river = rivers(area);
                for (int z = 0; z < area.depth; ++z) {
                    for (int x = 0; x < area.width; ++x) {
                        int& biome = grid.at(x, z);
                        if (river.at(x, z) != id(RIVER) || oceanic(biome)) {
                            continue;
                        }
                        const bool mushroom = categoryOf(biome) == MUSHROOM_FIELDS;
                        biome = id(biome == id(SNOWY_TUNDRA) ? FROZEN_RIVER : mushroom ? MUSHROOM_SHORE : RIVER);
                    }
                }
                return grid;
            };
        }

        // температура океанів: окрема карта з шуму
        Source oceanClimates(std::uint64_t seed) {
            JavaRandom random{seed};
            const auto noise = std::make_shared<const PerlinNoise>(random);
            return [noise](const BiomeArea& area) {
                BiomeGrid grid{area};
                for (int z = 0; z < area.depth; ++z) {
                    for (int x = 0; x < area.width; ++x) {
                        const double warmth = noise->at((area.x + x) / 8., (area.z + z) / 8., 0.);
                        grid.at(x, z) = id(warmth > 0.4    ? WARM_OCEAN
                                           : warmth > 0.2  ? LUKEWARM_OCEAN
                                           : warmth < -0.4 ? FROZEN_OCEAN
                                           : warmth < -0.2 ? COLD_OCEAN
                                                           : OCEAN);
                    }
                }
                return grid;
            };
        }

        Biome deepened(Biome ocean) {
            switch (ocean) {
                case LUKEWARM_OCEAN:
                    return DEEP_LUKEWARM_OCEAN;
                case OCEAN:
                    return DEEP_OCEAN;
                case COLD_OCEAN:
                    return DEEP_COLD_OCEAN;
                case FROZEN_OCEAN:
                    return DEEP_FROZEN_OCEAN;
                default:
                    return ocean;
            }
        }

        Source addOceans(Source land, Source oceans) {
            return [land = std::move(land), oceans = std::move(oceans)](const BiomeArea& area) {
                auto grid = oceans(area);
                const auto extreme = [](int ocean) { return ocean == id(WARM_OCEAN) || ocean == id(FROZEN_OCEAN); };
                // біля берега таких океанів не буває, тому для них дивимося ще на 8 клітинок навколо
                bool needsBorder = false;
                for (int z = 0; z < area.depth; ++z) {
                    for (int x = 0; x < area.width; ++x) {
                        needsBorder |= extreme(grid.at(x, z));
                    }
                }
                const int border = needsBorder ? 8 : 0;
                const auto ground = land(grown(area, border));
                const auto nearLand = [&](int x, int z) {
                    for (int dz = -8; dz <= 8; dz += 4) {
                        for (int dx = -8; dx <= 8; dx += 4) {
                            if (!oceanic(ground.at(x + border + dx, z + border + dz))) {
                                return true;
                            }
                        }
                    }
                    return false;
                };
                for (int z = 0; z < area.depth; ++z) {
                    for (int x = 0; x < area.width; ++x) {
                        int& biome = grid.at(x, z);
                        const int below = ground.at(x + border, z + border);
                        if (!oceanic(below)) {
                            biome = below;
                        } else if (extreme(biome) && nearLand(x, z)) {
                            biome = id(biome == id(WARM_OCEAN) ? LUKEWARM_OCEAN : COLD_OCEAN);
                        } else if (below == id(DEEP_OCEAN)) {
                            biome = id(deepened(static_cast<Biome>(biome)));
                        }
                    }
                }
                return grid;
            };
        }
    }  // namespace

    Relief reliefOf(Biome biome) {
        switch (biome) {
            case OCEAN:
            case FROZEN_OCEAN:
            case WARM_OCEAN:
            case LUKEWARM_OCEAN:
            case COLD_OCEAN:
                return {-1.f, 0.1f};
            case DEEP_OCEAN:
            case DEEP_WARM_OCEAN:
            case DEEP_LUKEWARM_OCEAN:
            case DEEP_COLD_OCEAN:
            case DEEP_FROZEN_OCEAN:
                return {-1.8f, 0.1f};
            case RIVER:
            case FROZEN_RIVER:
                return {-0.5f, 0.f};
            case PLAINS:
            case SUNFLOWER_PLAINS:
            case DESERT:
            case SNOWY_TUNDRA:
            case SAVANNA:
                return {0.125f, 0.05f};
            case MOUNTAINS:
            case WOODED_MOUNTAINS:
            case GRAVELLY_MOUNTAINS:
            case MODIFIED_GRAVELLY_MOUNTAINS:
                return {1.f, 0.5f};
            case FOREST:
            case JUNGLE:
            case JUNGLE_EDGE:
            case BIRCH_FOREST:
            case DARK_FOREST:
            case BADLANDS:
            case ERODED_BADLANDS:
            case BAMBOO_JUNGLE:
                return {0.1f, 0.2f};
            case TAIGA:
            case SNOWY_TAIGA:
            case GIANT_TAIGA:
            case GIANT_SPRUCE_TAIGA:
            case GIANT_SPRUCE_HILLS:
                return {0.2f, 0.2f};
            case SWAMP:
                return {-0.2f, 0.1f};
            case SNOWY_MOUNTAINS:
            case DESERT_HILLS:
            case WOODED_HILLS:
            case TAIGA_HILLS:
            case JUNGLE_HILLS:
            case BIRCH_HILLS:
            case SNOWY_TAIGA_HILLS:
            case GIANT_TAIGA_HILLS:
            case MODIFIED_WOODED_BADLANDS:
            case MODIFIED_BADLANDS_PLATEAU:
            case BAMBOO_HILLS:
                return {0.45f, 0.3f};
            case MUSHROOM_FIELDS:
                return {0.2f, 0.3f};
            case MUSHROOM_SHORE:
            case BEACH:
            case SNOWY_BEACH:
                return {0.f, 0.025f};
            case STONE_SHORE:
                return {0.1f, 0.8f};
            case SAVANNA_PLATEAU:
            case WOODED_BADLANDS:
            case BADLANDS_PLATEAU:
                return {1.5f, 0.025f};
            case DESERT_LAKES:
                return {0.225f, 0.25f};
            case FLOWER_FOREST:
                return {0.1f, 0.4f};
            case TAIGA_MOUNTAINS:
            case SNOWY_TAIGA_MOUNTAINS:
                return {0.3f, 0.4f};
            case SWAMP_HILLS:
                return {-0.1f, 0.3f};
            case ICE_SPIKES:
                return {0.425f, 0.45f};
            case MODIFIED_JUNGLE:
            case MODIFIED_JUNGLE_EDGE:
            case TALL_BIRCH_FOREST:
            case DARK_FOREST_HILLS:
                return {0.2f, 0.4f};
            case TALL_BIRCH_HILLS:
                return {0.55f, 0.5f};
            case SHATTERED_SAVANNA:
                return {0.3625f, 1.225f};
            case SHATTERED_PLATEAU:
                return {1.05f, 1.2125f};
            default:
                return {0.1f, 0.2f};
        }
    }

    bool isOceanic(Biome biome) {
        return biome == OCEAN || biome == FROZEN_OCEAN || biome == DEEP_OCEAN ||
               (biome >= WARM_OCEAN && biome <= DEEP_FROZEN_OCEAN);
    }

    bool isBadlands(Biome biome) {
        const auto category = categoryOf(id(biome));
        return category == BADLANDS || category == BADLANDS_PLATEAU;
    }

    BiomeMap116::BiomeMap116(std::uint64_t seed) {
        const auto salt = [seed](std::uint64_t number) { return layerSalt(seed, number); };

        // клімат; клітинка від 4096 до 256 блоків
        Source land = continents(salt(1));
        land = zoom(salt(2000), land, true);
        land = growLand(salt(1), land);
        land = zoom(salt(2001), land);
        land = growLand(salt(2), land);
        land = growLand(salt(50), land);
        land = growLand(salt(70), land);
        land = islands(salt(2), land);
        land = climates(salt(2), land);
        land = growLand(salt(3), land);
        land = coolEdges(land);
        land = warmEdges(land);
        land = rareClimates(salt(3), land);
        land = zoom(salt(2002), land);
        land = zoom(salt(2003), land);
        land = growLand(salt(4), land);
        land = mushrooms(salt(5), land);
        land = deepOceans(land);

        // річки
        const Source seeds = riverSeeds(salt(100), land);
        const Source numbers = zoom(salt(1001), zoom(salt(1000), seeds));  // за ними ж ставляться пагорби
        Source rivers = zoom(salt(1000), numbers);
        rivers = zoom(salt(1001), rivers);
        rivers = zoom(salt(1002), rivers);
        rivers = zoom(salt(1003), rivers);
        rivers = smooth(salt(1000), findRivers(rivers));

        // біоми; клітинка від 256 до 4 блоків
        Source biomes = bamboo(salt(1001), chooseBiomes(salt(200), land));
        biomes = zoom(salt(1001), zoom(salt(1000), biomes));
        biomes = biomeEdges(biomes);
        biomes = hills(salt(1000), biomes, numbers);
        biomes = sunflowers(salt(1001), biomes);
        biomes = zoom(salt(1000), biomes);
        biomes = growLand(salt(3), biomes);
        biomes = zoom(salt(1001), biomes);
        biomes = shores(biomes);
        biomes = zoom(salt(1002), biomes);
        biomes = zoom(salt(1003), biomes);
        biomes = smooth(salt(1000), biomes);

        Source oceans = oceanClimates(seed);
        for (std::uint64_t number = 2001; number <= 2006; ++number) {
            oceans = zoom(salt(number), oceans);
        }
        map_ = addOceans(addRivers(biomes, rivers), oceans);
    }
}  // namespace gc::world
