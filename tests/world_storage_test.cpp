#include <catch2/catch_test_macros.hpp>

#include "world/BlockStorage.hpp"
#include "world/FlatGenerator.hpp"

using namespace gc::world;

TEST_CASE("BlockStorage читає плоский світ") {
    const BlockStorage storage{4};

    CHECK(storage.getBlock(0, 16, 0) == airBlock());
    CHECK(storage.getBlock(0, 15, 0) != airBlock());
    CHECK(storage.getBlock(-1, 15, -1) != airBlock());
    CHECK(storage.getBlock(1000, 15, 0) == airBlock());
}

TEST_CASE("setBlock міняє лише один блок") {
    BlockStorage storage{4};
    const auto neighbour = storage.getBlock(-16, 5, 33);

    REQUIRE(storage.setBlock(-17, 5, 33, airBlock()));
    CHECK(storage.getBlock(-17, 5, 33) == airBlock());
    CHECK(storage.getBlock(-16, 5, 33) == neighbour);
    CHECK_FALSE(storage.setBlock(0, 16, 0, airBlock()));
}