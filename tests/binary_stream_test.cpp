#include <goodcore/protocol/binary_stream.hpp>

#include <catch2/catch_test_macros.hpp>

#include <limits>
#include <stdexcept>
#include <vector>

using namespace goodcore::protocol;
using Bytes = std::vector<std::uint8_t>;

TEST_CASE("known encodings") {
    BinaryWriter w;
    w.varuint(193);
    w.varint(-1);
    w.i32_be(2225);
    w.le<std::uint16_t>(256);
    REQUIRE(w.data() == Bytes{0xc1, 0x01, 0x01, 0x00, 0x00, 0x08, 0xb1, 0x00, 0x01});
}

TEST_CASE("round trip") {
    constexpr auto lo = std::numeric_limits<std::int64_t>::min();
    constexpr auto hi = std::numeric_limits<std::int64_t>::max();
    const Uuid id{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};

    BinaryWriter w;
    w.varint(lo);
    w.varint(hi);
    w.string("goodcore");
    w.uuid(id);
    w.vec3({1.5f, -2.0f, 0.0f});

    BinaryReader r{w.data()};
    REQUIRE(r.varint() == lo);
    REQUIRE(r.varint() == hi);
    REQUIRE(r.string() == "goodcore");
    REQUIRE(r.uuid() == id);
    const auto v = r.vec3();
    REQUIRE(v.x == 1.5f);
    REQUIRE(v.y == -2.0f);
    REQUIRE(r.remaining() == 0);
}

TEST_CASE("bad input throws") {
    const Bytes short_string{0x05, 'a'};
    REQUIRE_THROWS_AS(BinaryReader{short_string}.string(), std::out_of_range);

    const Bytes endless(11, 0xff);
    REQUIRE_THROWS_AS(BinaryReader{endless}.varuint(), std::out_of_range);
}
