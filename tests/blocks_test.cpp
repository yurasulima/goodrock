#include "world/block/Blocks.hpp"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <set>
#include <string_view>

#include "world/item/Items.hpp"

using namespace gc::world;

TEST_CASE("хеші збігаються з палітрою Minecraft") {
    CHECK(static_cast<std::uint32_t>(blocks::STONE.hash) == 0x80310e21u);
    CHECK(static_cast<std::uint32_t>(blocks::WATER.hash) == 0x483b8b2au);
    CHECK(static_cast<std::uint32_t>(blocks::BEDROCK.hash) == 0xf5ac7cfbu);
    CHECK(static_cast<std::uint32_t>(blockHash("minecraft:oak_log", {{"pillar_axis", "y"}})) == 0x313a7e23u);
}

TEST_CASE("тверді блоки") {
    CHECK(isSolid(blocks::STONE.hash));
    CHECK_FALSE(isSolid(blocks::AIR.hash));
    CHECK_FALSE(isSolid(blocks::WATER.hash));
    CHECK(isSolid(12345));  // невідомий
}

TEST_CASE("у реєстрі немає двох блоків з однаковим ім'ям або хешем") {
    std::set<std::string_view> names;
    std::set<std::int32_t> hashes;
    for (const auto& block : blocks::ALL) {
        CAPTURE(block.name);
        CHECK(names.insert(block.name).second);
        CHECK(hashes.insert(block.hash).second);
        CHECK(findBlock(block.hash)->name == block.name);
    }
    CHECK(findBlock(12345) == nullptr);
}

TEST_CASE("предмети не повторюються, а їхні блоки є в реєстрі") {
    std::set<std::int16_t> ids;
    for (const auto& item : ITEMS) {
        CAPTURE(item.name);
        CHECK(item.id != 0);  // 0 означає порожній слот
        CHECK(ids.insert(item.id).second);
        CHECK((item.block == 0 || findBlock(item.block) != nullptr));  // 0: просто предмет, не блок
        CHECK(findItem(item.id) == &item);
    }
    CHECK(findItem(0) == nullptr);
}

TEST_CASE("стани блока мають іти за алфавітом") {
    CHECK_THROWS(blockHash("minecraft:test", {{"b", true}, {"a", true}}));
    CHECK(blockHash("minecraft:test", {{"a", true}}) != blockHash("minecraft:test", {{"a", false}}));
}
