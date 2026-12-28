#include <catch2/catch_test_macros.hpp>

#include "world/gen/HillsGenerator.hpp"
#include "world/block/Blocks.hpp"

using namespace gc::world;

TEST_CASE("чанк збігається з висотою поверхні") {
    const auto chunk = HillsGenerator{}.generate(-20, 13);  // від'ємна координата
    for (int x = 0; x < 16; ++x) {
        for (int z = 0; z < 16; ++z) {
            const int top = HillsGenerator{}.surfaceHeight(-20 * 16 + x, 13 * 16 + z);
            CHECK(chunk.getBlock(x, top, z) != airBlock());
            const auto above = chunk.getBlock(x, top + 1, z);
            CHECK_FALSE((above == blocks::DIRT.hash || above == blocks::GRASS.hash || above == blocks::STONE.hash));
        }
    }
}

TEST_CASE("біля спавну рівно") {
    CHECK(HillsGenerator{}.surfaceHeight(8, 8) == 15);
    CHECK(HillsGenerator{}.surfaceHeight(20, 20) == 15);
}
