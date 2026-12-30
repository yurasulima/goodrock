#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <string>
#include <string_view>

#include "game/BlockBreak.hpp"
#include "game/BlockUse.hpp"
#include "game/Fences.hpp"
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
    constexpr float LOOK_SOUTH = 0.f;
    constexpr float LOOK_WEST = 90.f;
    constexpr float LOOK_NORTH = 180.f;
    constexpr float LOOK_EAST = -90.f;

    std::int32_t fence(bool east, bool north, bool south, bool west, std::string_view name = "minecraft:oak_fence") {
        return world::blockHash(name, {{"minecraft:connection_east", east},
                                       {"minecraft:connection_north", north},
                                       {"minecraft:connection_south", south},
                                       {"minecraft:connection_west", west}});
    }
    std::int32_t gate(std::string_view direction, bool open) {
        return world::blockHash("minecraft:fence_gate", {{"in_wall_bit", false},
                                                         {"minecraft:cardinal_direction", direction},
                                                         {"open_bit", open}});
    }
    std::int32_t stairs(int direction, std::string_view corner = "none") {
        return world::blockHash("minecraft:oak_stairs", {{"minecraft:corner", corner},
                                                         {"upside_down_bit", false},
                                                         {"weirdo_direction", std::int32_t{direction}}});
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
        void put(BlockPos at, std::string_view name) {
            put(at, world.blocks().types().find(name)->hash);
        }
        std::int32_t at(BlockPos pos) const {
            return world.blocks().getBlock(pos.x, pos.y, pos.z);
        }
        UseResult place(BlockPos at, std::string_view item, float yaw = 0.f) {
            return game::useBlock(world, {.at = {at.x, at.y - 1, at.z}, .face = 1, .item = world::itemId(item), .yaw = yaw})
                    .result;
        }
        UseResult click(BlockPos at, float yaw) {
            return game::useBlock(world, {.at = at, .face = 1, .yaw = yaw}).result;
        }

        game::World world{1};
    };
}  // namespace

TEST_CASE("паркан: з'єднується з сусідами й відпускає їх, порода не важлива") {
    Fixture f;
    CHECK(f.place(CENTER, "minecraft:oak_fence") == UseResult::ITEM_SPENT);
    CHECK(f.at(CENTER) == fence(false, false, false, false));

    CHECK(f.place(EAST, "minecraft:warped_fence") == UseResult::ITEM_SPENT);
    CHECK(f.at(CENTER) == fence(true, false, false, false));
    CHECK(f.at(EAST) == fence(false, false, false, true, "minecraft:warped_fence"));
    CHECK(f.place(NORTH, "minecraft:stone") == UseResult::ITEM_SPENT);
    CHECK(f.place(SOUTH, "minecraft:oak_fence") == UseResult::ITEM_SPENT);
    CHECK(f.place(WEST, "minecraft:fence_gate") == UseResult::ITEM_SPENT);
    CHECK(f.at(CENTER) == fence(true, true, true, true));
    CHECK(f.at(SOUTH) == fence(false, true, false, false));

    REQUIRE(game::removeBlock(f.world, EAST));
    CHECK(f.at(CENTER) == fence(false, true, true, true));
    REQUIRE(game::removeBlock(f.world, NORTH));
    CHECK(f.at(CENTER) == fence(false, false, true, true));
}

TEST_CASE("паркан: до листя, дверей, скрині й одного полублока не чіпляється") {
    for (const auto* name : {"minecraft:oak_leaves", "minecraft:wooden_door", "minecraft:trapdoor", "minecraft:chest",
                             "minecraft:ender_chest", "minecraft:oak_slab", "minecraft:azalea", "minecraft:oak_sapling",
                             "minecraft:water"}) {
        CAPTURE(name);
        Fixture f;
        f.put(CENTER, "minecraft:oak_fence");
        f.put(EAST, name);
        game::updateFences(f.world.blocks(), EAST);
        CHECK(f.at(CENTER) == fence(false, false, false, false));
    }
}

TEST_CASE("паркан: до сходинок чіпляється лише з боку рівної спини") {
    // куди піднімаються сходинки, що стоять на схід від паркана: 1 захід, тобто спиною до нього
    for (int direction = 0; direction < 4; ++direction) {
        CAPTURE(direction);
        Fixture f;
        f.put(CENTER, "minecraft:oak_fence");
        f.put(EAST, stairs(direction));
        game::updateFences(f.world.blocks(), EAST);
        CHECK(f.at(CENTER) == fence(direction == 1, false, false, false));
    }
    const struct {
        BlockPos at;
        int back;
        std::int32_t expected;
    } sides[]{{WEST, 0, fence(false, false, false, true)},
              {SOUTH, 3, fence(false, false, true, false)},
              {NORTH, 2, fence(false, true, false, false)}};
    for (const auto& [at, back, expected] : sides) {
        Fixture f;
        f.put(CENTER, "minecraft:oak_fence");
        f.put(at, stairs(back));
        game::updateFences(f.world.blocks(), at);
        CHECK(f.at(CENTER) == expected);
        f.put(at, stairs(back, "outer_left"));
        game::updateFences(f.world.blocks(), at);
        CHECK(f.at(CENTER) == fence(false, false, false, false));
    }
}

TEST_CASE("паркан: полублок, доповнений до цілого, стає стіною") {
    Fixture f;
    f.put(CENTER, "minecraft:oak_fence");
    CHECK(f.place(EAST, "minecraft:oak_slab") == UseResult::ITEM_SPENT);
    CHECK(f.at(CENTER) == fence(false, false, false, false));
    CHECK(game::useBlock(f.world, {.at = EAST, .face = 1, .item = world::itemId("minecraft:oak_slab")}).result ==
          UseResult::ITEM_SPENT);
    CHECK(f.at(CENTER) == fence(true, false, false, false));
}

TEST_CASE("паркан: у воді мокрий, і нове з'єднання води не виливає") {
    Fixture f;
    f.put(CENTER, world::blocks::WATER.hash);
    CHECK(f.place(CENTER, "minecraft:oak_fence") == UseResult::ITEM_SPENT);
    CHECK(f.place(EAST, "minecraft:oak_fence") == UseResult::ITEM_SPENT);
    CHECK(f.at(CENTER) == fence(true, false, false, false));
    CHECK(f.world.blocks().getLiquid(CENTER.x, CENTER.y, CENTER.z) == world::blocks::WATER.hash);
}

TEST_CASE("паркан: чіпляється до країв хвіртки, а не до проходу") {
    const struct {
        BlockPos at;
        bool alongX;
        std::int32_t connected;
    } sides[]{{EAST, true, fence(true, false, false, false)},
              {WEST, true, fence(false, false, false, true)},
              {SOUTH, false, fence(false, false, true, false)},
              {NORTH, false, fence(false, true, false, false)}};
    for (const auto& [at, alongX, connected] : sides) {
        for (const float yaw : {LOOK_SOUTH, LOOK_WEST, LOOK_NORTH, LOOK_EAST}) {
            CAPTURE(at.x, at.z, yaw);
            const bool acrossLook = (yaw == LOOK_SOUTH || yaw == LOOK_NORTH) == alongX;
            const auto expected = acrossLook ? connected : fence(false, false, false, false);
            Fixture f;
            f.put(CENTER, "minecraft:oak_fence");
            CHECK(f.place(at, "minecraft:fence_gate", yaw) == UseResult::ITEM_SPENT);
            CHECK(f.at(CENTER) == expected);
            CHECK(f.click(at, yaw) == UseResult::DONE);  // відчинена тримається так само
            game::updateFences(f.world.blocks(), at);
            CHECK(f.at(CENTER) == expected);
        }
    }
}

TEST_CASE("паркан і хвіртка: гравець стоїть скраю тієї ж клітинки, і це не заважає") {
    const struct {
        float x, z;
        std::string_view item;
        float yaw;
        bool placed;
    } cases[]{
            {8.05f, 8.5f, "minecraft:oak_fence", LOOK_EAST, true},
            {8.95f, 8.95f, "minecraft:oak_fence", LOOK_NORTH, true},
            {8.5f, 8.5f, "minecraft:oak_fence", LOOK_EAST, false},
            {8.05f, 8.5f, "minecraft:fence_gate", LOOK_EAST, true},
            {8.05f, 8.5f, "minecraft:fence_gate", LOOK_SOUTH, false},  // стулка пройшла б крізь гравця
            {8.5f, 8.95f, "minecraft:fence_gate", LOOK_NORTH, true},
            {8.05f, 8.5f, "minecraft:stone", LOOK_EAST, false},
    };
    for (const auto& [x, z, item, yaw, placed] : cases) {
        CAPTURE(x, z, item, yaw);
        Fixture f;
        f.world.addPlayer({.x = x, .y = 16.f, .z = z});
        CHECK(f.place(CENTER, item, yaw) == (placed ? UseResult::ITEM_SPENT : UseResult::REFUSED));
    }
}

TEST_CASE("хвіртка: дивиться туди, куди гравець, і відчиняється від нього") {
    const struct {
        float yaw;
        std::string_view facing;
    } looks[]{{LOOK_SOUTH, "south"}, {LOOK_WEST, "west"}, {LOOK_NORTH, "north"}, {LOOK_EAST, "east"}};
    for (const auto& [yaw, facing] : looks) {
        CAPTURE(facing);
        Fixture f;
        CHECK(f.place(CENTER, "minecraft:fence_gate", yaw) == UseResult::ITEM_SPENT);
        CHECK(f.at(CENTER) == gate(facing, false));
        CHECK(f.world.blocks().isSolid(CENTER.x, CENTER.y, CENTER.z));

        CHECK(f.click(CENTER, yaw) == UseResult::DONE);
        CHECK(f.at(CENTER) == gate(facing, true));
        CHECK_FALSE(f.world.blocks().isSolid(CENTER.x, CENTER.y, CENTER.z));
        CHECK(f.click(CENTER, yaw) == UseResult::DONE);
        CHECK(f.at(CENTER) == gate(facing, false));
    }
}

TEST_CASE("хвіртка: з іншого боку розвертається, а зачиняється як є") {
    Fixture f;
    f.put(CENTER, gate("south", false));
    CHECK(f.click(CENTER, LOOK_NORTH) == UseResult::DONE);
    CHECK(f.at(CENTER) == gate("north", true));
    CHECK(f.click(CENTER, LOOK_SOUTH) == UseResult::DONE);
    CHECK(f.at(CENTER) == gate("north", false));
    CHECK(f.click(CENTER, LOOK_EAST) == UseResult::DONE);
    CHECK(f.at(CENTER) == gate("north", true));
}

TEST_CASE("саджанець: приживається лише на землі й падає разом із нею") {
    for (const auto* item : {"minecraft:cherry_sapling", "minecraft:mangrove_propagule", "minecraft:azalea",
                             "minecraft:warped_fungus"}) {
        CAPTURE(item);
        Fixture f;
        CHECK(f.place(CENTER, item) == UseResult::REFUSED);
        CHECK(f.at(CENTER) == world::airBlock());
        for (const auto* soil : {"minecraft:grass_block", "minecraft:dirt", "minecraft:coarse_dirt", "minecraft:podzol",
                                 "minecraft:mycelium", "minecraft:farmland", "minecraft:muddy_mangrove_roots"}) {
            CAPTURE(soil);
            f.put({8, 15, 8}, soil);
            CHECK(f.place(CENTER, item) == UseResult::ITEM_SPENT);
            CHECK(f.at(CENTER) == world::items().blockOf(world::itemId(item)));
            REQUIRE(game::removeBlock(f.world, {8, 15, 8}));
            CHECK(f.at(CENTER) == world::airBlock());
        }
    }
}

TEST_CASE("саджанець: росте на місці трави, а гравець йому не заважає") {
    Fixture f;
    f.put({8, 15, 8}, world::blocks::GRASS.hash);
    f.put(CENTER, world::blocks::SHORT_GRASS.hash);
    f.world.addPlayer({.x = 8.5f, .y = 16.f, .z = 8.5f});
    const game::BlockUse use{.at = CENTER, .face = 2, .item = world::itemId("minecraft:oak_sapling")};
    CHECK(game::useBlock(f.world, use).result == UseResult::ITEM_SPENT);
    CHECK(f.at(CENTER) == world::blockHash("minecraft:oak_sapling", {{"age_bit", false}}));
}

TEST_CASE("листя: поставлене гравцем не опадає, з дикого випадає свій саджанець") {
    Fixture f;
    CHECK(f.place(CENTER, "minecraft:cherry_leaves") == UseResult::ITEM_SPENT);
    CHECK(f.at(CENTER) == world::blockHash("minecraft:cherry_leaves", {{"persistent_bit", true}, {"update_bit", false}}));

    const auto types = world::vanillaBlocks();
    int kinds = 0;
    for (const auto& item : world::items().all()) {
        const auto* block = types.find(item.name);
        if (!block || !types.has<world::Leaves>(*block)) {
            continue;
        }
        CAPTURE(item.name);
        ++kinds;
        const auto* loot = types.get<world::Loot>(*block);
        REQUIRE(loot);
        if (item.name == "minecraft:mangrove_leaves") {
            CHECK(world::dropOf(types, *block, nullptr) == nullptr);
            continue;
        }
        CHECK(loot->chance < 0.1f);
        const auto* drop = world::dropOf(types, *block, nullptr);
        REQUIRE(drop);
        CHECK(types.has<world::NeedsSoil>(*types.find(drop->name)));
    }
    CHECK(kinds == 14);
}

TEST_CASE("дерево: у кожної породи є весь набір, і все збирається з її дощок") {
    const auto types = world::vanillaBlocks();
    const auto made = [](const std::string& item, const std::string& from) {
        const auto id = world::itemId(item);
        const auto source = world::itemId(from);
        for (const auto& recipe : world::recipes().all()) {
            if (recipe.output == id && std::ranges::any_of(recipe.input, [&](const world::Ingredient& part) {
                    return !part.isTag && part.accepts(source);
                })) {
                return recipe.count;
            }
        }
        return 0;
    };
    for (const std::string wood : {"oak", "spruce", "birch", "jungle", "acacia", "dark_oak", "mangrove", "poplar",
                                   "cherry", "pale_oak", "bamboo", "crimson", "warped"}) {
        CAPTURE(wood);
        const bool isOak = wood == "oak";
        const auto planks = "minecraft:" + wood + "_planks";
        const struct {
            std::string item;
            int count;
        } parts[]{{"minecraft:" + wood + "_stairs", 4},
                  {"minecraft:" + wood + "_slab", 6},
                  {"minecraft:" + wood + "_fence", 3},
                  {isOak ? "minecraft:fence_gate" : "minecraft:" + wood + "_fence_gate", 1},
                  {isOak ? "minecraft:wooden_door" : "minecraft:" + wood + "_door", 3},
                  {isOak ? "minecraft:trapdoor" : "minecraft:" + wood + "_trapdoor", 2}};
        const bool burns = wood != "crimson" && wood != "warped";
        for (const auto& [item, count] : parts) {
            CAPTURE(item);
            CHECK(made(item, planks) == count);
            const auto* block = types.find(item);
            REQUIRE(block);
            CHECK(world::dropOf(types, *block, nullptr)->name == item);
            CHECK((world::items().burnTime(world::itemId(item)) > 0) == burns);
        }
        if (wood == "bamboo") {
            CHECK(made(planks, "minecraft:bamboo_block") == 2);
            CHECK(made(planks, "minecraft:stripped_bamboo_block") == 2);
            continue;
        }
        const std::string log = burns ? "_log" : "_stem";
        const std::string bark = burns ? "_wood" : "_hyphae";
        for (const std::string prefix : {"minecraft:", "minecraft:stripped_"}) {
            CHECK(made(planks, prefix + wood + log) == 4);
            CHECK(made(planks, prefix + wood + bark) == 4);
            CHECK(made(prefix + wood + bark, prefix + wood + log) == 3);
        }
    }
}
