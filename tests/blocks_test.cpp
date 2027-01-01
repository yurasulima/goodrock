#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <set>
#include <stdexcept>
#include <string_view>

#include "game/Placement.hpp"
#include "world/block/BlockRegistry.hpp"
#include "world/item/Items.hpp"

using namespace gc::world;

TEST_CASE("хеші збігаються з палітрою Minecraft") {
    CHECK(static_cast<std::uint32_t>(blocks::STONE.hash) == 0x80310e21u);
    CHECK(static_cast<std::uint32_t>(blocks::WATER.hash) == 0x483b8b2au);
    CHECK(static_cast<std::uint32_t>(blocks::BEDROCK.hash) == 0xf5ac7cfbu);
    CHECK(static_cast<std::uint32_t>(blockHash("minecraft:oak_log", {{"pillar_axis", "y"}})) == 0x313a7e23u);
}

TEST_CASE("тверді блоки") {
    const auto types = vanillaBlocks();
    CHECK(types.isSolid(blocks::STONE.hash));
    CHECK_FALSE(types.isSolid(blocks::AIR.hash));
    CHECK_FALSE(types.isSolid(blocks::WATER.hash));
    CHECK(types.isSolid(12345));  // невідомий
}

TEST_CASE("стан блока веде до свого виду") {
    const auto types = vanillaBlocks();
    const auto* upright = types.find(blocks::OAK_LOG.hash);
    const auto* lying = types.find(blockHash("minecraft:oak_log", {{"pillar_axis", "x"}}));
    REQUIRE(upright);
    REQUIRE(lying);
    CHECK(upright != lying);
    CHECK(upright->type == lying->type);
    CHECK(types.get<Mineable>(*lying)->hardness == 2.f);
    CHECK(types.get<BlockType>(*lying)->name == "minecraft:oak_log");
    CHECK(types.find(12345) == nullptr);
}

TEST_CASE("вид отримує стан на кожне поєднання властивостей") {
    BlockRegistry types;
    types.add("minecraft:test", {flag("a"), number("b", 2)}, Mineable{1.f});
    for (const bool a : {false, true}) {
        for (const std::int32_t b : {0, 1, 2}) {
            CHECK(types.find(blockHash("minecraft:test", {{"a", a}, {"b", b}})) != nullptr);
        }
    }
    CHECK(types.find(blockHash("minecraft:test", {{"a", true}, {"b", 3}})) == nullptr);
}

TEST_CASE("одна властивість змінюється, решта лишається") {
    BlockRegistry types;
    types.add("minecraft:test", {flag("a"), number("b", 2), words("c", {"x", "y"})});
    const auto hash = [](bool a, std::int32_t b, std::string_view c) {
        return blockHash("minecraft:test", {{"a", a}, {"b", b}, {"c", c}});
    };
    const auto* block = types.find(hash(true, 1, "y"));
    REQUIRE(block);
    CHECK(types.with(*block, {{"a", false}}) == hash(false, 1, "y"));
    CHECK(types.with(*block, {{"b", 2}}) == hash(true, 2, "y"));
    CHECK(types.with(*block, {{"b", 0}}) == hash(true, 0, "y"));
    CHECK(types.with(*block, {{"c", "x"}}) == hash(true, 1, "x"));
    CHECK(types.with(*block, {{"c", "y"}}) == block->hash);
    CHECK(types.with(*block, {{"c", "x"}, {"a", false}}) == hash(false, 1, "x"));
    CHECK(types.isOn(*block, "a"));
    CHECK_FALSE(types.isOn(*types.find(hash(false, 1, "y")), "a"));
    CHECK_FALSE(types.isOn(*block, "d"));
    CHECK(types.with(*block, {{"b", 3}}) == block->hash);     // такого значення немає
    CHECK(types.with(*block, {{"d", true}}) == block->hash);  // такої властивості немає
}

TEST_CASE("колода лягає вздовж осі грані, камінь однаковий завжди") {
    const auto types = vanillaBlocks();
    const auto log = [](std::string_view axis) { return blockHash("minecraft:oak_log", {{"pillar_axis", axis}}); };
    const std::string_view axes[]{"y", "y", "z", "z", "x", "x"};
    for (int face = 0; face < 6; ++face) {
        CAPTURE(face);
        CHECK(gc::game::placedState(types, blocks::OAK_LOG.hash, {.face = face}) == log(axes[face]));
        CHECK(gc::game::placedState(types, blocks::STONE.hash, {.face = face}) == blocks::STONE.hash);
    }
}

TEST_CASE("люк повертається до гравця і чіпляється до верху або до низу") {
    const auto types = vanillaBlocks();
    const auto trapdoor = types.find("minecraft:trapdoor")->hash;
    const auto placed = [&](int face, bool upperHalf, float yaw) {
        return gc::game::placedState(types, trapdoor, {.face = face, .upperHalf = upperHalf, .yaw = yaw});
    };
    const auto state = [](std::int32_t direction, bool top) {
        return blockHash("minecraft:trapdoor",
                         {{"direction", direction}, {"open_bit", false}, {"upside_down_bit", top}});
    };
    CHECK(placed(1, false, 0.f) == state(3, false));     // на південь
    CHECK(placed(1, false, 90.f) == state(0, false));    // на захід
    CHECK(placed(1, false, 180.f) == state(2, false));   // на північ
    CHECK(placed(1, false, -180.f) == state(2, false));  // теж на північ
    CHECK(placed(1, false, -90.f) == state(1, false));   // на схід
    CHECK(placed(1, false, 270.f) == state(1, false));
    CHECK(placed(1, true, 0.f) == state(3, false));  // на підлогу: завжди внизу
    CHECK(placed(0, false, 0.f) == state(3, true));  // на стелю: завжди вгорі
    CHECK(placed(4, true, 0.f) == state(3, true));
    CHECK(placed(4, false, 0.f) == state(3, false));
}

TEST_CASE("усі колоди й люки повертаються, а залізний люк рукою не відкрити") {
    const auto types = vanillaBlocks();
    int logs = 0;
    int trapdoors = 0;
    for (const auto& item : items().all()) {
        CAPTURE(item.name);
        const auto* block = types.find(items().blockOf(item.id));
        if (!block) {
            continue;
        }
        if (types.has<Pillar>(*block)) {
            ++logs;
            CHECK(types.with(*block, {{"pillar_axis", "x"}}) == blockHash(item.name, {{"pillar_axis", "x"}}));
        }
        if (types.has<Trapdoor>(*block)) {
            ++trapdoors;
            CHECK(types.with(*block, {{"direction", 2}}) != block->hash);
            CHECK(types.has<Opens>(*block) == (item.name != "minecraft:iron_trapdoor"));
        }
    }
    CHECK(logs == 61);  // 50 колод, глибинний сланець і 9 ланцюгів
    CHECK(trapdoors == 22);
}

TEST_CASE("крізь відкритий люк можна пройти") {
    const auto types = vanillaBlocks();
    const auto* closed = types.find("minecraft:trapdoor");
    REQUIRE(closed);
    CHECK(closed->solid);
    CHECK_FALSE(types.isSolid(types.with(*closed, {{"open_bit", true}})));
}

TEST_CASE("ванільні блоки знають свої компоненти") {
    const auto types = vanillaBlocks();
    CHECK(types.get<Mineable>(*types.find(blocks::BEDROCK.hash)) == nullptr);
    CHECK(types.get<Mineable>(*types.find(blocks::WATER.hash)) == nullptr);
    CHECK(types.get<Loot>(*types.find(blocks::STONE.hash))->item == "minecraft:cobblestone");
}

TEST_CASE("предмет ставить потрібний стан блока") {
    const auto blockOf = [](std::int16_t id) { return items().blockOf(id); };
    CHECK(blockOf(itemId("minecraft:oak_log")) == blocks::OAK_LOG.hash);
    CHECK(blockOf(itemId("minecraft:trapdoor")) ==
          blockHash("minecraft:trapdoor", {{"direction", 0}, {"open_bit", false}, {"upside_down_bit", false}}));
    CHECK(blockOf(itemId("minecraft:stick")) == 0);
}

TEST_CASE("меч, кайло, лук і елітри не складаються й не ставляться") {
    for (const auto id : {itemId("minecraft:iron_sword"), itemId("minecraft:iron_pickaxe"), itemId("minecraft:bow"),
                          itemId("minecraft:elytra")}) {
        CAPTURE(id);
        CHECK(items().find(id)->category == Category::EQUIPMENT);
        CHECK(items().maxStack(id) == 1);
        CHECK(items().blockOf(id) == 0);
    }
}

TEST_CASE("компонент є лише в того виду, якому його дали") {
    struct Glows {
        int light;
    };
    BlockRegistry types;
    types.add(blocks::GLOWSTONE.name, Glows{15});
    types.add(blocks::STONE.name);
    const auto* glows = types.get<Glows>(*types.find(blocks::GLOWSTONE.hash));
    REQUIRE(glows);
    CHECK(glows->light == 15);
    CHECK(types.get<Glows>(*types.find(blocks::STONE.hash)) == nullptr);
}

TEST_CASE("той самий блок двічі не додати") {
    BlockRegistry types;
    types.add(blocks::STONE.name);
    CHECK_THROWS_AS(types.add(blocks::STONE.name), std::logic_error);
}

TEST_CASE("предмети не повторюються, а їхні блоки є в реєстрі") {
    const auto types = vanillaBlocks();
    std::set<std::int16_t> ids;
    std::set<std::string_view> names;
    for (const auto& item : items().all()) {
        CAPTURE(item.name);
        CHECK(item.id != 0);  // 0 означає порожній слот
        CHECK(ids.insert(item.id).second);
        CHECK(names.insert(item.name).second);
        CHECK(items().find(item.id) == &item);
        CHECK(items().find(item.name) == &item);
    }
    for (const auto& item : items().all()) {
        const auto* places = items().get<PlacesBlock>(item);
        if (!places) {
            continue;  // просто предмет, не блок
        }
        CAPTURE(item.name);
        const auto* block = types.find(places->block);
        REQUIRE(block);
        CHECK(types.get<BlockType>(*block)->name == item.name);
    }
    CHECK(items().find(std::int16_t{0}) == nullptr);
}

TEST_CASE("стани блока мають іти за алфавітом") {
    CHECK_THROWS(blockHash("minecraft:test", {{"b", true}, {"a", true}}));
    CHECK(blockHash("minecraft:test", {{"a", true}}) != blockHash("minecraft:test", {{"a", false}}));
}

TEST_CASE("предмети отримують компоненти за ім'ям") {
    ItemRegistry registry;
    registry.add("test:cake", 1, Category::ITEMS);
    registry.add("test:stick", 2, Category::ITEMS);
    registry.set("test:cake", MaxStack{1}, PlacesBlock{blocks::STONE.hash});
    CHECK(registry.maxStack(1) == 1);
    CHECK(registry.blockOf(1) == blocks::STONE.hash);
    CHECK(registry.maxStack(2) == ItemRegistry::DEFAULT_STACK);
    CHECK(registry.blockOf(2) == 0);
    CHECK(registry.maxStack(3) == ItemRegistry::DEFAULT_STACK);  // такого немає
    CHECK_THROWS_AS(registry.set("test:caek", MaxStack{1}), std::logic_error);
    CHECK_THROWS_AS(registry.add("test:cake", 4, Category::ITEMS), std::logic_error);
    CHECK_THROWS_AS(registry.add("test:pie", 1, Category::ITEMS), std::logic_error);
}
