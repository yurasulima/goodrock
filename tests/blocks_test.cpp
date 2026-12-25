#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <set>
#include <stdexcept>
#include <string_view>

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

TEST_CASE("ванільні блоки знають свої компоненти") {
    const auto types = vanillaBlocks();
    const auto* torch = types.find(blockHash("minecraft:torch", {{"torch_facing_direction", "top"}}));
    REQUIRE(torch);
    CHECK_FALSE(torch->solid);
    CHECK(types.get<Mineable>(*types.find(blocks::BEDROCK.hash)) == nullptr);
    CHECK(types.get<Mineable>(*types.find(blocks::WATER.hash)) == nullptr);
    CHECK(types.get<Loot>(*types.find(blocks::STONE.hash))->item == "minecraft:cobblestone");
}

TEST_CASE("предмет ставить потрібний стан блока") {
    const auto blockOf = [](std::int16_t id) { return findItem(id)->block; };
    CHECK(blockOf(itemId("minecraft:oak_log")) == blocks::OAK_LOG.hash);
    CHECK(blockOf(itemId("minecraft:piston")) == blockHash("minecraft:piston", {{"facing_direction", 1}}));
    CHECK(blockOf(itemId("minecraft:stick")) == 0);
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
    for (const auto& item : ITEMS) {
        CAPTURE(item.name);
        CHECK(item.id != 0);  // 0 означає порожній слот
        CHECK(ids.insert(item.id).second);
        CHECK(names.insert(item.name).second);
        CHECK(findItem(item.id) == &item);
    }
    for (const auto& item : ITEMS) {
        if (item.block == 0) {
            continue;  // просто предмет, не блок
        }
        CAPTURE(item.name);
        const auto* block = types.find(item.block);
        REQUIRE(block);
        CHECK(types.get<BlockType>(*block)->name == item.name);
    }
    CHECK(findItem(0) == nullptr);
}

TEST_CASE("стани блока мають іти за алфавітом") {
    CHECK_THROWS(blockHash("minecraft:test", {{"b", true}, {"a", true}}));
    CHECK(blockHash("minecraft:test", {{"a", true}}) != blockHash("minecraft:test", {{"a", false}}));
}
