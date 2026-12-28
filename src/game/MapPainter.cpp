#include "MapPainter.hpp"

#include <algorithm>
#include <array>

namespace gc::game {
    namespace {
        using world::Chunk;

        constexpr int CHUNKS = Maps::SIZE / Chunk::SIZE;  // чанків по кожному боці мапи
        constexpr int PER_TICK = 2;                       // уся мапа за 32 тіки
        constexpr int SIGHT = 128;                        // далі за стільки блоків мапа не домальовується

        // ділення з округленням униз: -1 / 128 має бути -1
        int floorDiv(int value, int by) {
            return value >= 0 ? value / by : -((by - 1 - value) / by);
        }

        // яскравість у відсотках від 255, як у ванілі
        enum Shade : int { DARK = 180, NORMAL = 220, BRIGHT = 255 };

        std::uint8_t shaded(std::uint8_t channel, Shade shade) {
            return static_cast<std::uint8_t>(channel * shade / 255);
        }

        // що глибше, то темніше; на межі двох відтінків точки йдуть у шаховому порядку
        Shade waterShade(int depth, bool even) {
            const float value = static_cast<float>(depth) * 0.1f + (even ? 0.f : 0.2f);
            return value < 0.5f ? BRIGHT : value > 0.9f ? DARK : NORMAL;
        }
    }  // namespace

    std::int64_t MapPainter::create(Maps& maps, int x, int z, std::mt19937& random) {
        const Maps::Region region{floorDiv(x + Maps::SIZE / 2, Maps::SIZE), floorDiv(z + Maps::SIZE / 2, Maps::SIZE)};
        auto map = Maps::terrainId(region, random());
        while (maps.find(map)) {
            map = Maps::terrainId(region, random());
        }
        maps.set(map, Maps::Pixels(Maps::BYTES));  // усе прозоре: чистий папір
        return map;
    }

    void MapPainter::paint(const world::BlockStorage& blocks, Maps& maps, std::int64_t map, int x, int z,
                           std::uint64_t tick) {
        const auto region = Maps::regionOf(map);
        if (!region || !maps.find(map)) {
            return;
        }
        // лівий верхній чанк мапи
        const int left = region->x * CHUNKS - CHUNKS / 2;
        const int top = region->z * CHUNKS - CHUNKS / 2;
        for (int i = 0; i < PER_TICK; ++i) {
            const int turn = static_cast<int>((tick * PER_TICK + i) % (CHUNKS * CHUNKS));
            const int cx = left + turn % CHUNKS;
            const int cz = top + turn / CHUNKS;
            const std::int64_t dx = cx * Chunk::SIZE + Chunk::SIZE / 2 - x;
            const std::int64_t dz = cz * Chunk::SIZE + Chunk::SIZE / 2 - z;
            if (dx * dx + dz * dz <= SIGHT * SIGHT) {
                paintChunk(blocks, maps, map, cx, cz);
            }
        }
    }

    void MapPainter::paintChunk(const world::BlockStorage& blocks, Maps& maps, std::int64_t map, int cx, int cz) {
        const auto* chunk = blocks.chunk(cx, cz);
        if (!chunk) {
            return;  // не завантажений: лишається те, що намальовано раніше
        }
        const auto* north = blocks.chunk(cx, cz - 1);
        Maps::Tile tile{};
        for (int x = 0; x < Chunk::SIZE; ++x) {
            // схил видно за різницею висоти із сусідом на півночі
            auto previous = north ? surface(blocks, *north, x, Chunk::SIZE - 1) : std::nullopt;
            for (int z = 0; z < Chunk::SIZE; ++z) {
                const auto here = surface(blocks, *chunk, x, z);
                if (here) {
                    Shade shade = NORMAL;
                    if (here->water > 0) {
                        shade = waterShade(here->water, (x + z) % 2 == 0);
                    } else if (previous && previous->y != here->y) {
                        shade = here->y > previous->y ? BRIGHT : DARK;
                    }
                    auto* pixel = &tile[static_cast<std::size_t>((z * Chunk::SIZE + x) * 4)];
                    pixel[0] = shaded(here->color.red, shade);
                    pixel[1] = shaded(here->color.green, shade);
                    pixel[2] = shaded(here->color.blue, shade);
                    pixel[3] = 255;
                }
                previous = here;
            }
        }
        const auto region = *Maps::regionOf(map);
        maps.draw(map, cx - (region.x * CHUNKS - CHUNKS / 2), cz - (region.z * CHUNKS - CHUNKS / 2), tile);
    }

    std::optional<MapPainter::Surface> MapPainter::surface(const world::BlockStorage& blocks, const Chunk& chunk, int x,
                                                           int z) {
        const auto& cubes = chunk.subChunks();
        std::optional<Surface> water;
        for (int cube = static_cast<int>(cubes.size()) - 1; cube >= 0; --cube) {
            const auto& storage = cubes[static_cast<std::size_t>(cube)];
            if (storage.bits() == 0 && storage.palette().front() == world::airBlock()) {
                continue;  // порожній куб: у небі таких більшість
            }
            for (int y = Chunk::SIZE - 1; y >= 0; --y) {
                const auto block = storage.get(x, y, z);
                if (block == world::airBlock() && !water) {
                    continue;
                }
                const auto& look = lookOf(blocks.types(), block);
                if (water && !look.water) {
                    return water;  // дно
                }
                if (look.water) {
                    if (!water) {
                        water = Surface{Chunk::MIN_Y + cube * Chunk::SIZE + y, *look.color, 0};
                    }
                    ++water->water;
                } else if (look.color) {
                    return Surface{Chunk::MIN_Y + cube * Chunk::SIZE + y, *look.color, 0};
                }
            }
        }
        return water;
    }

    const MapPainter::Look& MapPainter::lookOf(const world::BlockRegistry& types, std::int32_t block) {
        if (const auto it = looks_.find(block); it != looks_.end()) {
            return it->second;
        }
        Look look{std::nullopt, false};
        if (const auto* found = types.find(block)) {
            look = {world::mapColor(types.get<world::BlockType>(*found)->name), types.has<world::Liquid>(*found)};
        }
        return looks_.emplace(block, look).first->second;
    }
}  // namespace gc::game
