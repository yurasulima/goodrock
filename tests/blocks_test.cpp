#include <catch2/catch_test_macros.hpp>

#include "world/block/Blocks.hpp"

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