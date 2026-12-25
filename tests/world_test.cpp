#include <catch2/catch_test_macros.hpp>

#include "server/ChunkEncoder.hpp"

TEST_CASE("FlatGenerator chunk payload", "[world]") {
    auto payload = gc::server::flatChunkPayload();
    REQUIRE(!payload.empty());
}
