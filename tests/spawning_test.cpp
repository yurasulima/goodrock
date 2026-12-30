#include <algorithm>
#include <catch2/catch_test_macros.hpp>

#include "game/Spawning.hpp"
#include "world/Light.hpp"
#include "world/block/Blocks.hpp"

using namespace gc;
using world::blocks::AIR;
using world::blocks::STONE;

namespace {
    constexpr int FLOOR = 200;  // високо над пагорбами

    std::int32_t blockNamed(const world::BlockStorage& blocks, const char* name) {
        return blocks.types().find(name)->hash;
    }

    // кімната 9x4x9 зі стінами зі STONE, усередині темно
    world::BlockStorage room() {
        world::BlockStorage blocks{1};
        for (int x = 3; x <= 13; ++x) {
            for (int z = 3; z <= 13; ++z) {
                for (int y = FLOOR; y <= FLOOR + 5; ++y) {
                    const bool wall = x == 3 || x == 13 || z == 3 || z == 13 || y == FLOOR || y == FLOOR + 5;
                    blocks.setBlock(x, y, z, wall ? STONE.hash : AIR.hash);
                }
            }
        }
        return blocks;
    }
}  // namespace

TEST_CASE("просто неба світло 15, у закритій кімнаті 0") {
    const auto blocks = room();
    CHECK(world::skyLight(blocks, {8, FLOOR + 6, 8}) == 15);
    CHECK(world::skyLight(blocks, {8, FLOOR + 1, 8}) == 0);
    CHECK(world::blockLight(blocks, {8, FLOOR + 1, 8}) == 0);
}

TEST_CASE("світло факела слабшає на 1 за крок і не проходить крізь стіну") {
    auto blocks = room();
    blocks.setBlock(4, FLOOR + 1, 4, blockNamed(blocks, "minecraft:torch"));
    CHECK(world::blockLight(blocks, {4, FLOOR + 1, 4}) == 14);
    CHECK(world::blockLight(blocks, {9, FLOOR + 1, 4}) == 9);
    CHECK(world::blockLight(blocks, {1, FLOOR + 1, 4}) == 0);
    blocks.setBlock(4, FLOOR + 1, 4, AIR.hash);
    CHECK(world::blockLight(blocks, {9, FLOOR + 1, 4}) == 0);
}

TEST_CASE("світло йде крізь скло") {
    auto blocks = room();
    blocks.setBlock(4, FLOOR + 1, 4, blockNamed(blocks, "minecraft:torch"));
    blocks.setBlock(3, FLOOR + 1, 4, blockNamed(blocks, "minecraft:glass"));
    CHECK(world::blockLight(blocks, {1, FLOOR + 1, 4}) == 11);
}

TEST_CASE("моб стає на дах і на підлогу кімнати, але не туди, де низько чи вода") {
    auto blocks = room();
    const auto has = [&](int y) {
        const auto spots = game::standingSpots(blocks, 8, 8);
        return std::ranges::find(spots, core::BlockPos{8, y, 8}) != spots.end();
    };
    CHECK(has(FLOOR + 6));
    CHECK(has(FLOOR + 1));
    blocks.setBlock(8, FLOOR + 2, 8, STONE.hash);
    CHECK_FALSE(has(FLOOR + 1));
    blocks.setBlock(8, FLOOR + 2, 8, AIR.hash);
    blocks.setBlock(8, FLOOR + 1, 8, world::blocks::WATER.hash);
    CHECK_FALSE(has(FLOOR + 1));
}

TEST_CASE("удень темно лише в кімнаті, вночі й надворі, а факел рятує завжди") {
    auto blocks = room();
    const core::BlockPos inside{8, FLOOR + 1, 8};
    const core::BlockPos roof{8, FLOOR + 6, 8};
    CHECK(game::isDark(blocks, inside, false));
    CHECK_FALSE(game::isDark(blocks, roof, false));
    CHECK(game::isDark(blocks, roof, true));
    blocks.setBlock(9, FLOOR + 1, 8, blockNamed(blocks, "minecraft:torch"));
    CHECK_FALSE(game::isDark(blocks, inside, true));
}

TEST_CASE("ніч для монстрів триває від 13188 до 22812") {
    CHECK_FALSE(game::isNight(13'187));
    CHECK(game::isNight(13'188));
    CHECK(game::isNight(24'000 + 18'000));
    CHECK_FALSE(game::isNight(22'813));
}
