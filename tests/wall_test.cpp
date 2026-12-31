#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <string>
#include <string_view>

#include "game/BlockBreak.hpp"
#include "game/BlockUse.hpp"
#include "game/Fences.hpp"
#include "game/PathFinder.hpp"
#include "game/World.hpp"
#include "world/block/Blocks.hpp"
#include "world/item/Items.hpp"
#include "world/item/Recipes.hpp"

using namespace gc;
using core::BlockPos;
using game::UseResult;

namespace {
    constexpr BlockPos CENTER{8, 16, 8};
    constexpr BlockPos EAST{9, 16, 8};
    constexpr BlockPos WEST{7, 16, 8};
    constexpr BlockPos SOUTH{8, 16, 9};
    constexpr BlockPos NORTH{8, 16, 7};
    constexpr BlockPos ABOVE{8, 17, 8};
    constexpr std::string_view COBBLE = "minecraft:cobblestone_wall";
    constexpr std::string_view NONE = "none";
    constexpr std::string_view SHORT_SIDE = "short";
    constexpr std::string_view TALL_SIDE = "tall";

    struct Look {
        std::string_view east = NONE, north = NONE, south = NONE, west = NONE;
        bool post = true;
    };

    std::int32_t wall(const Look& look, std::string_view name = COBBLE) {
        return world::blockHash(name, {{"wall_connection_type_east", look.east},
                                       {"wall_connection_type_north", look.north},
                                       {"wall_connection_type_south", look.south},
                                       {"wall_connection_type_west", look.west},
                                       {"wall_post_bit", look.post}});
    }

    struct Fixture {
        Fixture() {
            for (int x = 5; x <= 11; ++x) {
                for (int z = 5; z <= 11; ++z) {
                    put({x, 15, z}, world::blocks::STONE.hash);
                    for (int y = 16; y <= 20; ++y) {
                        put({x, y, z}, world::airBlock());
                    }
                }
            }
        }
        void put(BlockPos at, std::int32_t block) {
            REQUIRE(world.blocks().setBlock(at.x, at.y, at.z, block));
        }
        // ставить і повідомляє сусідів
        void set(BlockPos at, std::int32_t block) {
            put(at, block);
            game::updateFences(world.blocks(), at);
        }
        void set(BlockPos at, std::string_view name) {
            set(at, types().find(name)->hash);
        }
        // забір зі сходу на захід через CENTER
        void row(int y = 16) {
            for (const auto& at : {WEST, CENTER, EAST}) {
                set({at.x, y, at.z}, COBBLE);
            }
        }
        const world::BlockRegistry& types() const {
            return world.blocks().types();
        }
        std::int32_t at(BlockPos pos) const {
            return world.blocks().getBlock(pos.x, pos.y, pos.z);
        }
        UseResult place(BlockPos at, std::string_view item, float yaw = 0.f) {
            return game::useBlock(world, {.at = {at.x, at.y - 1, at.z}, .face = 1, .item = world::itemId(item), .yaw = yaw})
                    .result;
        }

        game::World world{1};
    };
}  // namespace

TEST_CASE("кам'яний забір: сам стоїть стовпчиком, у рівному ряду стовпчик зникає") {
    Fixture f;
    CHECK(f.place(CENTER, COBBLE) == UseResult::ITEM_SPENT);
    CHECK(f.at(CENTER) == wall({}));

    CHECK(f.place(EAST, "minecraft:tuff_wall") == UseResult::ITEM_SPENT);
    CHECK(f.at(CENTER) == wall({.east = SHORT_SIDE}));
    CHECK(f.at(EAST) == wall({.west = SHORT_SIDE}, "minecraft:tuff_wall"));

    CHECK(f.place(WEST, "minecraft:stone") == UseResult::ITEM_SPENT);
    CHECK(f.at(CENTER) == wall({.east = SHORT_SIDE, .west = SHORT_SIDE, .post = false}));

    CHECK(f.place(SOUTH, COBBLE) == UseResult::ITEM_SPENT);
    CHECK(f.at(CENTER) == wall({.east = SHORT_SIDE, .south = SHORT_SIDE, .west = SHORT_SIDE}));

    REQUIRE(game::removeBlock(f.world, WEST));
    CHECK(f.at(CENTER) == wall({.east = SHORT_SIDE, .south = SHORT_SIDE}));
    REQUIRE(game::removeBlock(f.world, EAST));
    REQUIRE(game::removeBlock(f.world, SOUTH));
    CHECK(f.at(CENTER) == wall({}));
}

TEST_CASE("кам'яний забір: до дерев'яного паркана, листя, дверей і полублока не чіпляється") {
    for (const auto* name : {"minecraft:oak_fence", "minecraft:oak_leaves", "minecraft:wooden_door",
                             "minecraft:trapdoor", "minecraft:chest", "minecraft:oak_slab", "minecraft:water"}) {
        CAPTURE(name);
        Fixture f;
        f.set(CENTER, COBBLE);
        f.set(EAST, name);
        CHECK(f.at(CENTER) == wall({}));
    }
    Fixture f;
    f.set(CENTER, "minecraft:oak_fence");
    const auto alone = f.at(CENTER);
    f.set(EAST, COBBLE);
    CHECK(f.at(CENTER) == alone);
}

TEST_CASE("кам'яний забір і хвіртка: чіпляється до її країв, а вона стає нижчою") {
    Fixture f;
    f.set(EAST, COBBLE);
    CHECK(f.place(CENTER, "minecraft:fence_gate") == UseResult::ITEM_SPENT);  // дивиться на південь, край на схід
    const auto isLow = [&] { return f.types().isOn(*f.types().find(f.at(CENTER)), "in_wall_bit"); };
    CHECK(f.at(EAST) == wall({.west = SHORT_SIDE}));
    CHECK(isLow());
    REQUIRE(game::removeBlock(f.world, EAST));
    CHECK_FALSE(isLow());

    f.set(SOUTH, COBBLE);  // з боку проходу
    CHECK(f.at(SOUTH) == wall({}));
    CHECK_FALSE(isLow());
}

TEST_CASE("кам'яний забір: під цілим блоком з'єднання високі, під тонким ні") {
    const struct {
        std::string_view above;
        Look look;
    } cases[]{
            {"minecraft:stone", {.east = TALL_SIDE, .west = TALL_SIDE, .post = false}},
            {"minecraft:oak_slab", {.east = TALL_SIDE, .west = TALL_SIDE, .post = false}},
            {"minecraft:oak_leaves", {.east = TALL_SIDE, .west = TALL_SIDE, .post = false}},
            {"minecraft:trapdoor", {.east = TALL_SIDE, .west = TALL_SIDE, .post = false}},
            {"minecraft:oak_fence", {.east = SHORT_SIDE, .west = SHORT_SIDE, .post = true}},
            {COBBLE, {.east = SHORT_SIDE, .west = SHORT_SIDE, .post = true}},
            {"minecraft:water", {.east = SHORT_SIDE, .west = SHORT_SIDE, .post = false}},
    };
    for (const auto& [above, look] : cases) {
        CAPTURE(above);
        Fixture f;
        f.row();
        f.set(ABOVE, above);
        CHECK(f.at(CENTER) == wall(look));
        f.set(ABOVE, world::airBlock());
        CHECK(f.at(CENTER) == wall({.east = SHORT_SIDE, .west = SHORT_SIDE, .post = false}));
    }
}

TEST_CASE("кам'яний забір: верхній полублок і перевернуті сходинки накривають лише те, чого торкаються") {
    Fixture f;
    f.row();
    f.set(ABOVE, world::blockHash("minecraft:oak_slab", {{"minecraft:vertical_half", std::string_view{"top"}}}));
    CHECK(f.at(CENTER) == wall({.east = SHORT_SIDE, .west = SHORT_SIDE, .post = false}));
    f.set(ABOVE, world::blockHash("minecraft:oak_stairs", {{"minecraft:corner", NONE},
                                                           {"upside_down_bit", true},
                                                           {"weirdo_direction", std::int32_t{0}}}));  // на схід
    CHECK(f.at(CENTER) == wall({.east = TALL_SIDE, .west = SHORT_SIDE, .post = false}));
}

TEST_CASE("кам'яний забір: факел зверху потребує стовпчика, люк відкрили, і забір уже не накритий") {
    Fixture f;
    f.row();
    CHECK(f.place(ABOVE, "minecraft:torch") == UseResult::ITEM_SPENT);
    CHECK(f.at(CENTER) == wall({.east = SHORT_SIDE, .west = SHORT_SIDE, .post = true}));
    REQUIRE(game::removeBlock(f.world, ABOVE));
    CHECK(f.at(CENTER) == wall({.east = SHORT_SIDE, .west = SHORT_SIDE, .post = false}));

    f.set(ABOVE, "minecraft:trapdoor");
    CHECK(f.at(CENTER) == wall({.east = TALL_SIDE, .west = TALL_SIDE, .post = false}));
    CHECK(game::useBlock(f.world, {.at = ABOVE, .face = 1}).result == UseResult::DONE);
    CHECK(f.at(CENTER) == wall({.east = SHORT_SIDE, .west = SHORT_SIDE, .post = false}));
}

TEST_CASE("кам'яний забір: зміна нагорі доходить до самого низу стіни") {
    Fixture f;
    for (int y = 16; y <= 19; ++y) {
        f.row(y);
    }
    const auto middle = [](std::string_view height, bool post) {
        return wall({.east = height, .west = height, .post = post});
    };
    CHECK(f.at({8, 19, 8}) == middle(SHORT_SIDE, false));
    for (int y = 16; y <= 18; ++y) {
        CHECK(f.at({8, y, 8}) == middle(TALL_SIDE, false));
    }
    f.set({8, 20, 8}, COBBLE);  // стовпчик нагорі тягнеться крізь усю стіну
    CHECK(f.at({8, 19, 8}) == middle(SHORT_SIDE, true));
    for (int y = 16; y <= 18; ++y) {
        CHECK(f.at({8, y, 8}) == middle(TALL_SIDE, true));
    }
    REQUIRE(game::removeBlock(f.world, {8, 20, 8}));
    CHECK(f.at({8, 16, 8}) == middle(TALL_SIDE, false));
}

TEST_CASE("кам'яний забір: моби не вистрибують, світло проходить, вода лишається") {
    Fixture f;
    f.set(CENTER, COBBLE);
    CHECK_FALSE(game::canStand(f.world.blocks(), ABOVE));
    CHECK_FALSE(f.types().find(f.at(CENTER))->opaque);

    f.put(CENTER, world::blocks::WATER.hash);
    f.set(CENTER, COBBLE);
    f.set(EAST, COBBLE);
    CHECK(f.at(CENTER) == wall({.east = SHORT_SIDE}));
    CHECK(f.world.blocks().getLiquid(CENTER.x, CENTER.y, CENTER.z) == world::blocks::WATER.hash);
}

TEST_CASE("кам'яний забір: усі 37 видів є, ламаються своїм інструментом і мають рецепт") {
    const Fixture f;
    const world::Tool pickaxe{.kind = world::ToolKind::PICKAXE, .tier = world::ToolTier::WOOD};
    const world::Tool shovel{.kind = world::ToolKind::SHOVEL, .tier = world::ToolTier::WOOD};
    int walls = 0;
    for (const auto& item : world::items().all()) {
        const std::string name{item.name};
        if (!name.ends_with("_wall")) {
            continue;
        }
        CAPTURE(name);
        ++walls;
        const auto* block = f.types().find(name);
        REQUIRE(block);
        CHECK(block->hash == wall({.post = false}, name));  // цей стан ставить предмет у data/items.json
        CHECK(f.types().has<world::Wall>(*block));
        const auto* tool = name == "minecraft:snow_brick_wall" ? &shovel : &pickaxe;
        CHECK(world::dropOf(f.types(), *block, tool) == &item);
        CHECK(world::dropOf(f.types(), *block, nullptr) == nullptr);

        int recipes = 0;
        for (const auto& recipe : world::recipes().all()) {
            if (recipe.output == item.id) {
                ++recipes;
                CHECK(recipe.count == 6);
                CHECK(recipe.input.size() == 6);
            }
        }
        CHECK(recipes == 1);
    }
    CHECK(walls == 37);
}
