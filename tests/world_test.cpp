#include <catch2/catch_test_macros.hpp>
#include "world/FlatGenerator.hpp"

TEST_CASE("FlatGenerator chunk payload", "[world]") {
    auto payload = gc::world::flatChunkPayload();
    REQUIRE(!payload.empty());
}
