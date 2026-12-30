#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <string_view>

#include "game/BlockBreak.hpp"
#include "game/BlockUse.hpp"
#include "game/Placement.hpp"
#include "game/Stairs.hpp"
#include "game/World.hpp"
#include "world/block/Blocks.hpp"
#include "world/item/Items.hpp"
#include "world/item/Recipes.hpp"

using namespace gc;
using core::BlockPos;
using game::UseResult;

namespace {
    // як у грі: 0 схід, 1 захід, 2 південь, 3 північ
    constexpr int EAST = 0;
    constexpr int WEST = 1;
    constexpr int SOUTH = 2;
    constexpr int NORTH = 3;
    constexpr BlockPos STEP[]{{1, 0, 0}, {-1, 0, 0}, {0, 0, 1}, {0, 0, -1}};
    constexpr float YAW[]{-90.f, 90.f, 0.f, 180.f};
    // за годинниковою стрілкою, якщо дивитися згори
    constexpr int CLOCKWISE[]{SOUTH, NORTH, WEST, EAST};

    constexpr BlockPos CENTER{8, 16, 8};
    constexpr int TOP = 1;

    std::int32_t stairs(int direction, std::string_view corner = "none", bool upsideDown = false,
                        std::string_view name = "minecraft:oak_stairs") {
        return world::blockHash(name, {{"minecraft:corner", corner},
                                       {"upside_down_bit", upsideDown},
                                       {"weirdo_direction", std::int32_t{direction}}});
    }

    BlockPos beside(BlockPos at, int direction) {
        return {at.x + STEP[direction].x, at.y, at.z + STEP[direction].z};
    }

    struct Fixture {
        Fixture() {
            for (int x = 5; x <= 11; ++x) {
                for (int z = 5; z <= 11; ++z) {
                    put({x, 15, z}, world::blocks::STONE.hash);
                    put({x, 16, z}, world::airBlock());
                    put({x, 17, z}, world::airBlock());
                }
            }
        }

        void put(BlockPos at, std::int32_t block) {
            REQUIRE(world.blocks().setBlock(at.x, at.y, at.z, block));
        }
        std::int32_t at(BlockPos pos) const {
            return world.blocks().getBlock(pos.x, pos.y, pos.z);
        }
        // гравець стоїть осторонь, дивиться в бік direction і клацає по підлозі
        void place(BlockPos at, int direction, std::string_view item = "minecraft:oak_stairs") {
            const auto outcome = game::useBlock(
                    world,
                    {.at = {at.x, at.y - 1, at.z}, .face = TOP, .item = world::itemId(item), .yaw = YAW[direction]});
            REQUIRE(outcome.result == UseResult::ITEM_SPENT);
        }

        game::World world{1};
    };
}  // namespace

TEST_CASE("сходинки: стани збігаються з ванільними, предмет ставить рівні") {
    const auto types = world::vanillaBlocks();
    int kinds = 0;
    for (const auto& item : world::items().all()) {
        const auto* block = types.find(world::items().blockOf(item.id));
        if (!block || !types.has<world::Stairs>(*block)) {
            continue;
        }
        CAPTURE(item.name);
        ++kinds;
        CHECK(item.name.ends_with("_stairs"));
        CHECK(block->hash == stairs(EAST, "none", false, item.name));
        for (int direction = 0; direction < 4; ++direction) {
            for (const bool upsideDown : {false, true}) {
                for (const auto* corner : {"none", "inner_left", "inner_right", "outer_left", "outer_right"}) {
                    const auto* state = types.find(stairs(direction, corner, upsideDown, item.name));
                    REQUIRE(state);
                    CHECK(state->type == block->type);
                    CHECK(state->solid);
                    CHECK(types.valueOf(*state, "weirdo_direction") == direction);
                    CHECK(types.valueOf(*state, "upside_down_bit") == (upsideDown ? 1 : 0));
                }
            }
        }
        CHECK(types.valueOf(*block, "немає такої") == 0);
    }
    CHECK(kinds == 102);
}

TEST_CASE("сходинки: піднімаються від гравця, а вгорі чи на стелі перевернуті") {
    const auto types = world::vanillaBlocks();
    const auto placed = [&](game::Placement how) { return game::placedState(types, stairs(EAST), how); };
    for (int direction = 0; direction < 4; ++direction) {
        CAPTURE(direction);
        const float yaw = YAW[direction];
        CHECK(placed({.face = TOP, .upperHalf = true, .yaw = yaw}) == stairs(direction));
        CHECK(placed({.face = 0, .upperHalf = false, .yaw = yaw}) == stairs(direction, "none", true));
        CHECK(placed({.face = 4, .upperHalf = false, .yaw = yaw}) == stairs(direction));
        CHECK(placed({.face = 4, .upperHalf = true, .yaw = yaw}) == stairs(direction, "none", true));
    }
}

TEST_CASE("сходинки: чотири кути в кожному напрямку, матеріал сусіда не важливий") {
    for (int facing = 0; facing < 4; ++facing) {
        const int right = CLOCKWISE[facing];
        const int left = right ^ 1;
        const struct {
            int side, neighbour;
            std::string_view corner;
        } cases[]{
                {facing, left, "outer_left"},
                {facing, right, "outer_right"},
                {facing ^ 1, left, "inner_left"},
                {facing ^ 1, right, "inner_right"},
        };
        for (const bool upsideDown : {false, true}) {
            for (const auto& [side, neighbour, corner] : cases) {
                CAPTURE(facing, upsideDown, corner);
                Fixture f;
                f.put(CENTER, stairs(facing, "none", upsideDown));
                const auto next = beside(CENTER, side);
                f.put(next, stairs(neighbour, "none", upsideDown, "minecraft:stone_stairs"));
                game::updateStairs(f.world.blocks(), next);
                CHECK(f.at(CENTER) == stairs(facing, corner, upsideDown));
            }
        }
    }
}

TEST_CASE("сходинки: перевернуті, паралельні та звичайні блоки кута не дають") {
    for (const auto block : {stairs(NORTH, "none", true), stairs(EAST), stairs(WEST), world::blocks::STONE.hash}) {
        Fixture f;
        f.put(CENTER, stairs(EAST, "inner_left"));
        f.put(beside(CENTER, EAST), block);
        game::updateStairs(f.world.blocks(), CENTER);
        CHECK(f.at(CENTER) == stairs(EAST));
    }
}

TEST_CASE("сходинки: рівний ряд не ламається через сусіда збоку") {
    const struct {
        int side, neighbour, blocking;
    } cases[]{{EAST, NORTH, SOUTH}, {EAST, SOUTH, NORTH}, {WEST, NORTH, NORTH}, {WEST, SOUTH, SOUTH}};
    for (const auto& [side, neighbour, blocking] : cases) {
        CAPTURE(side, neighbour);
        Fixture f;
        f.put(CENTER, stairs(EAST));
        f.put(beside(CENTER, side), stairs(neighbour));
        f.put(beside(CENTER, blocking), stairs(EAST));
        game::updateStairs(f.world.blocks(), CENTER);
        CHECK(f.at(CENTER) == stairs(EAST));
    }
}

TEST_CASE("сходинки: зовнішній кут важливіший за внутрішній") {
    Fixture f;
    f.put(CENTER, stairs(EAST));
    f.put(beside(CENTER, EAST), stairs(NORTH));
    f.put(beside(CENTER, WEST), stairs(SOUTH));
    game::updateStairs(f.world.blocks(), CENTER);
    CHECK(f.at(CENTER) == stairs(EAST, "outer_left"));
}

TEST_CASE("сходинки: кут з'являється, коли ставлять сусіда, і зникає, коли його ламають") {
    Fixture f;
    f.place(CENTER, EAST);
    CHECK(f.at(CENTER) == stairs(EAST));

    const auto next = beside(CENTER, EAST);
    f.place(next, NORTH);
    CHECK(f.at(CENTER) == stairs(EAST, "outer_left"));
    CHECK(f.at(next) == stairs(NORTH));

    REQUIRE(game::removeBlock(f.world, next));
    CHECK(f.at(CENTER) == stairs(EAST));
}

TEST_CASE("сходинки: щойно поставлені самі стають кутом") {
    Fixture f;
    f.place(beside(CENTER, WEST), NORTH);
    f.place(CENTER, EAST);
    CHECK(f.at(CENTER) == stairs(EAST, "inner_left"));
}

TEST_CASE("сходинки: у воді стають мокрими, і кут води не виливає") {
    Fixture f;
    f.put(CENTER, world::blocks::WATER.hash);
    f.place(CENTER, EAST);
    CHECK(f.world.blocks().getLiquid(CENTER.x, CENTER.y, CENTER.z) == world::blocks::WATER.hash);
    f.place(beside(CENTER, EAST), NORTH);
    CHECK(f.at(CENTER) == stairs(EAST, "outer_left"));
    CHECK(f.world.blocks().getLiquid(CENTER.x, CENTER.y, CENTER.z) == world::blocks::WATER.hash);
}

TEST_CASE("сходинки: випадають самі, кам'яні лише від кайла, і на всі є рецепт") {
    const auto types = world::vanillaBlocks();
    const auto* oak = types.find(stairs(NORTH, "inner_left", true));
    const auto* stone = types.find("minecraft:stone_stairs");
    const auto* pickaxe = world::items().toolOf(world::itemId("minecraft:wooden_pickaxe"));
    REQUIRE(world::dropOf(types, *oak, nullptr));
    CHECK(world::dropOf(types, *oak, nullptr)->name == "minecraft:oak_stairs");
    CHECK(world::dropOf(types, *stone, nullptr) == nullptr);
    CHECK(world::dropOf(types, *stone, pickaxe)->name == "minecraft:stone_stairs");

    int recipes = 0;
    for (const auto& recipe : world::recipes().all()) {
        if (world::items().find(recipe.output)->name.ends_with("_stairs")) {
            ++recipes;
            CHECK(recipe.count == 4);
            CHECK(recipe.width == 3);
            CHECK(recipe.height == 3);
        }
    }
    CHECK(recipes == 102);
}

TEST_CASE("сходинки з вовни знімають рукою, з бетону лише кайлом") {
    const auto types = world::vanillaBlocks();
    const auto* pickaxe = world::items().toolOf(world::itemId("minecraft:wooden_pickaxe"));
    const auto* wool = types.find("minecraft:pink_wool_stairs");
    const auto* concrete = types.find("minecraft:light_blue_concrete_stairs");
    REQUIRE(pickaxe != nullptr);
    REQUIRE(wool != nullptr);
    REQUIRE(concrete != nullptr);
    CHECK(world::dropOf(types, *wool, nullptr)->name == "minecraft:pink_wool_stairs");
    CHECK(world::dropOf(types, *concrete, nullptr) == nullptr);
    CHECK(world::dropOf(types, *concrete, pickaxe)->name == "minecraft:light_blue_concrete_stairs");
}
