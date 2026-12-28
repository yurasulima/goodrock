#include "game/Digging.hpp"

#include <catch2/catch_test_macros.hpp>
#include <string>
#include <string_view>
#include <utility>

#include "core/BinaryStream.hpp"
#include "protocol/packets/InputActions.hpp"
#include "world/item/Items.hpp"

using namespace gc;

TEST_CASE("час копання рукою") {
    const auto types = world::vanillaBlocks();
    const auto ticks = [&](const world::BlockId& id) {
        return game::digTicks(*types.get<world::Mineable>(*types.find(id.hash)), nullptr);
    };
    const auto mineable = [&](const world::BlockId& id) {
        return types.get<world::Mineable>(*types.find(id.hash)) != nullptr;
    };
    CHECK(ticks(world::blocks::DIRT) == 15);
    CHECK(ticks(world::blocks::GLASS) == 9);
    CHECK(ticks(world::blocks::OAK_LOG) == 60);
    CHECK(ticks(world::blocks::STONE) == 150);  // без кайла довго
    CHECK_FALSE(mineable(world::blocks::BEDROCK));
    CHECK_FALSE(mineable(world::blocks::AIR));
    CHECK_FALSE(mineable(world::blocks::WATER));
}

TEST_CASE("що випадає з блока") {
    const auto types = world::vanillaBlocks();
    const auto drop = [&](std::int32_t hash) { return world::dropOf(types, *types.find(hash), nullptr); };
    CHECK(drop(world::blocks::GRASS.hash)->name == world::blocks::DIRT.name);
    CHECK(drop(world::blocks::OAK_LOG.hash)->name == world::blocks::OAK_LOG.name);
    CHECK(drop(world::blocks::STONE.hash) == nullptr);  // потрібне кайло
    CHECK(drop(world::blocks::GLASS.hash) == nullptr);
    // лежача колода падає тим самим предметом
    CHECK(drop(world::blockHash("minecraft:oak_log", {{"pillar_axis", "x"}}))->name == world::blocks::OAK_LOG.name);
}

TEST_CASE("залізне кайло: швидкість і що випадає") {
    const auto types = world::vanillaBlocks();
    const auto* pickaxe = world::items().toolOf(world::itemId("minecraft:iron_pickaxe"));
    REQUIRE(pickaxe);
    const auto ticks = [&](std::string_view name) {
        return game::digTicks(*types.get<world::Mineable>(*types.find(name)), pickaxe);
    };
    const auto drops = [&](std::string_view name) {
        return world::dropOf(types, *types.find(name), pickaxe) != nullptr;
    };
    CHECK(ticks("minecraft:stone") == 8);
    CHECK(ticks("minecraft:cobblestone") == 10);
    CHECK(ticks("minecraft:iron_block") == 25);
    CHECK(ticks("minecraft:dirt") == 15);        // для землі потрібна лопата: як рукою
    CHECK(ticks("minecraft:obsidian") == 3500);  // рівень замалий: як рукою
    CHECK(ticks("minecraft:snow") == 20);

    CHECK(world::dropOf(types, *types.find("minecraft:stone"), pickaxe)->name == "minecraft:cobblestone");
    CHECK(drops("minecraft:diamond_block"));
    CHECK(drops("minecraft:dirt"));
    CHECK_FALSE(drops("minecraft:obsidian"));
    CHECK_FALSE(drops("minecraft:snow"));
    CHECK_FALSE(drops("minecraft:glass"));
}

TEST_CASE("залізна сокира: дерево швидко, решта як рукою") {
    const auto types = world::vanillaBlocks();
    const auto* axe = world::items().toolOf(world::itemId("minecraft:iron_axe"));
    REQUIRE(axe);
    CHECK(world::items().durabilityOf(world::itemId("minecraft:iron_axe")) == 250);
    CHECK(world::items().maxStack(world::itemId("minecraft:iron_axe")) == 1);
    const auto ticks = [&](std::string_view name, const world::Tool* tool) {
        return game::digTicks(*types.get<world::Mineable>(*types.find(name)), tool);
    };
    CHECK(ticks("minecraft:oak_log", axe) == 10);
    CHECK(ticks("minecraft:stripped_bamboo_block", axe) == 10);
    CHECK(ticks("minecraft:birch_planks", axe) == 10);
    CHECK(ticks("minecraft:crafting_table", axe) == 13);
    CHECK(ticks("minecraft:wooden_door", axe) == 15);
    CHECK(ticks("minecraft:warped_trapdoor", axe) == 15);
    CHECK(ticks("minecraft:copper_door", axe) == 90);  // мідь для кайла
    CHECK(ticks("minecraft:copper_door", world::items().toolOf(world::itemId("minecraft:iron_pickaxe"))) == 15);
    CHECK(ticks("minecraft:stone", axe) == 150);
    CHECK(world::dropOf(types, *types.find("minecraft:stone"), axe) == nullptr);
}

TEST_CASE("залізна лопата: земля й сніг") {
    const auto types = world::vanillaBlocks();
    const auto* shovel = world::items().toolOf(world::itemId("minecraft:iron_shovel"));
    REQUIRE(shovel);
    const auto ticks = [&](std::string_view name) {
        return game::digTicks(*types.get<world::Mineable>(*types.find(name)), shovel);
    };
    CHECK(ticks("minecraft:dirt") == 3);
    CHECK(ticks("minecraft:grass_block") == 3);
    CHECK(ticks("minecraft:grass_path") == 4);
    CHECK(ticks("minecraft:gravel") == 3);
    CHECK(ticks("minecraft:snow") == 1);
    CHECK(ticks("minecraft:oak_log") == 60);
    CHECK(world::canHarvest(*types.get<world::Mineable>(*types.find("minecraft:snow")), shovel));
    CHECK(world::dropOf(types, *types.find("minecraft:grass_path"), shovel)->name == "minecraft:dirt");
}

TEST_CASE("дерев'яні й кам'яні інструменти") {
    const auto types = world::vanillaBlocks();
    const auto& items = world::items();
    const auto tool = [&](std::string_view name) { return items.toolOf(items.find(name)->id); };
    const auto ticks = [&](std::string_view block, std::string_view with) {
        return game::digTicks(*types.get<world::Mineable>(*types.find(block)), tool(with));
    };
    const auto drops = [&](std::string_view block, std::string_view with) {
        return world::dropOf(types, *types.find(block), tool(with)) != nullptr;
    };
    CHECK(ticks("minecraft:stone", "minecraft:wooden_pickaxe") == 23);
    CHECK(ticks("minecraft:stone", "minecraft:stone_pickaxe") == 12);
    CHECK(ticks("minecraft:oak_log", "minecraft:wooden_axe") == 30);
    CHECK(ticks("minecraft:oak_log", "minecraft:stone_axe") == 15);
    CHECK(ticks("minecraft:dirt", "minecraft:wooden_shovel") == 8);
    CHECK(ticks("minecraft:dirt", "minecraft:stone_shovel") == 4);

    CHECK(drops("minecraft:stone", "minecraft:wooden_pickaxe"));
    CHECK_FALSE(drops("minecraft:iron_block", "minecraft:wooden_pickaxe"));  // залізо бере вже кам'яне
    CHECK(drops("minecraft:iron_block", "minecraft:stone_pickaxe"));
    CHECK_FALSE(drops("minecraft:diamond_block", "minecraft:stone_pickaxe"));  // а алмаз лише залізне

    for (const auto* name : {"pickaxe", "axe", "shovel"}) {
        const auto* wooden = items.find("minecraft:wooden_" + std::string{name});
        const auto* stone = items.find("minecraft:stone_" + std::string{name});
        REQUIRE((wooden && stone));
        CHECK(items.durabilityOf(wooden->id) == 59);
        CHECK(items.durabilityOf(stone->id) == 131);
        CHECK(items.maxStack(wooden->id) == 1);
        CHECK(items.maxStack(stone->id) == 1);
    }
}

TEST_CASE("слабке кайло не бере міцний блок") {
    const world::Tool wooden{world::ToolKind::PICKAXE, world::ToolTier::WOOD, 2.f};
    const world::Mineable iron{5.f, world::ToolKind::PICKAXE, world::ToolTier::STONE};
    CHECK_FALSE(world::canHarvest(iron, &wooden));
    CHECK(game::digTicks(iron, &wooden) == 500);
}

TEST_CASE("дії копання читаються з пакета руху") {
    core::BinaryWriter w;
    w.varuint(2);  // прапорці
    w.varint(35);
    w.varint(3);
    w.varuint(1);
    w.varuint(0);
    w.varint(2);
    w.f32(0.f);
    w.f32(0.f);
    w.varuint(1000);
    w.vec3({0.f, 0.f, 0.f});
    w.boolean(false);  // кліку немає
    w.boolean(true);   // запит: копав предметом
    w.varint(-5);
    w.varuint(1);
    w.varuint(9);
    w.u8(11);
    w.varint(0);
    w.varint(0);
    w.i32(7);
    w.varuint(0);
    w.i32(0);
    w.boolean(true);  // дії з блоками
    w.varuint(2);
    w.varint(protocol::BlockAction::DESTROY);
    w.blockPos(-3, 15, 8);
    w.varint(1);
    w.varint(protocol::BlockAction::CONTINUE);
    w.blockPos(-4, 15, 8);
    w.varint(5);

    protocol::InputActions actions;
    core::BinaryReader r{w.data()};
    actions.read(r);
    REQUIRE(actions.request);
    CHECK(actions.request->id == -5);
    CHECK(actions.request->supported);
    REQUIRE(actions.blocks.size() == 2);
    CHECK(actions.blocks[0].action == protocol::BlockAction::DESTROY);
    CHECK(actions.blocks[0].x == -3);
    CHECK(actions.blocks[1].z == 8);
    CHECK(actions.blocks[1].face == 5);
}

TEST_CASE("залізна мотика: листя, а земля як рукою") {
    const auto types = world::vanillaBlocks();
    const auto* hoe = world::items().toolOf(world::itemId("minecraft:iron_hoe"));
    REQUIRE(hoe);
    const auto ticks = [&](std::string_view name) {
        return game::digTicks(*types.get<world::Mineable>(*types.find(name)), hoe);
    };
    CHECK(ticks("minecraft:oak_leaves") == 1);
    CHECK(ticks("minecraft:dirt") == 15);
    CHECK(world::items().durabilityOf(world::itemId("minecraft:iron_hoe")) == 250);
    CHECK(world::items().maxStack(world::itemId("minecraft:iron_hoe")) == 1);
    CHECK(world::dropOf(types, *types.find("minecraft:farmland"), nullptr)->name == "minecraft:dirt");
}

TEST_CASE("інструменти з усіх матеріалів") {
    struct Material {
        std::string name;
        world::ToolTier tier;
        float speed;
        int durability;
    };
    const Material materials[]{
            {"wooden", world::ToolTier::WOOD, 2.f, 59},          {"stone", world::ToolTier::STONE, 4.f, 131},
            {"copper", world::ToolTier::STONE, 5.f, 190},        {"golden", world::ToolTier::WOOD, 12.f, 32},
            {"iron", world::ToolTier::IRON, 6.f, 250},           {"diamond", world::ToolTier::DIAMOND, 8.f, 1561},
            {"netherite", world::ToolTier::DIAMOND, 9.f, 2031},
    };
    const std::pair<std::string, world::ToolKind> kinds[]{{"pickaxe", world::ToolKind::PICKAXE},
                                                          {"axe", world::ToolKind::AXE},
                                                          {"shovel", world::ToolKind::SHOVEL},
                                                          {"hoe", world::ToolKind::HOE}};
    const auto& items = world::items();
    for (const auto& material : materials) {
        for (const auto& [suffix, kind] : kinds) {
            const auto name = "minecraft:" + material.name + "_" + suffix;
            CAPTURE(name);
            const auto id = world::itemId(name);
            const auto* tool = items.toolOf(id);
            REQUIRE(tool);
            CHECK(tool->kind == kind);
            CHECK(tool->tier == material.tier);
            CHECK(tool->speed == material.speed);
            CHECK(items.durabilityOf(id) == material.durability);
            CHECK(items.maxStack(id) == 1);
            CHECK(items.burnTime(id) == (material.name == "wooden" ? 200 : 0));
        }
    }
}

TEST_CASE("алмазне кайло бере обсидіан, а золоте швидке, але слабке") {
    const auto types = world::vanillaBlocks();
    const auto tool = [](std::string_view name) { return world::items().toolOf(world::itemId(name)); };
    const auto ticks = [&](std::string_view block, std::string_view with) {
        return game::digTicks(*types.get<world::Mineable>(*types.find(block)), tool(with));
    };
    const auto drops = [&](std::string_view block, std::string_view with) {
        return world::dropOf(types, *types.find(block), tool(with)) != nullptr;
    };
    CHECK(ticks("minecraft:obsidian", "minecraft:diamond_pickaxe") == 132);
    CHECK(drops("minecraft:obsidian", "minecraft:diamond_pickaxe"));
    CHECK(drops("minecraft:obsidian", "minecraft:netherite_pickaxe"));
    CHECK(ticks("minecraft:stone", "minecraft:golden_pickaxe") == 4);
    CHECK_FALSE(drops("minecraft:iron_ore", "minecraft:golden_pickaxe"));
    CHECK(drops("minecraft:iron_ore", "minecraft:copper_pickaxe"));
    CHECK_FALSE(drops("minecraft:diamond_ore", "minecraft:copper_pickaxe"));
}
