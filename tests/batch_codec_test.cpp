#include <catch2/catch_test_macros.hpp>
#include "protocol/BatchCodec.hpp"
#include <vector>
#include <cstddef>
#include <tracy/Tracy.hpp>


using namespace gc::protocol;

TEST_CASE("BatchCodec decompress uncompressed", "[batch_codec]") {
    std::vector<std::byte> raw = {std::byte{0xff}, std::byte{0x01}, std::byte{0x02}, std::byte{0x03}};
    auto decompressed = decompress(raw);
    REQUIRE(decompressed.has_value());
    REQUIRE(decompressed->size() == 3);
    REQUIRE((*decompressed)[0] == std::byte{0x01});
}
