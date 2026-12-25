#include <array>
#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>

#include "core/BinaryStream.hpp"

using namespace gc::core;
TEST_CASE("BinaryStream serialization and deserialization", "[binary_stream]") {
    BinaryWriter writer;
    writer.u8(42);
    writer.boolean(true);
    writer.boolean(false);
    writer.i32(-12345);
    writer.i32Be(54321);
    writer.f32(3.14f);
    writer.varuint(300);
    writer.varint(-150);
    writer.string("Hello, Bedrock!");

    Uuid uuid = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};
    writer.uuid(uuid);

    Vec3 vec{1.5f, 2.5f, 3.5f};
    writer.vec3(vec);

    writer.blockPos(10, -5, 20);

    auto bytes = writer.data();
    BinaryReader reader(bytes);

    REQUIRE(reader.u8() == 42);
    REQUIRE(reader.boolean() == true);
    REQUIRE(reader.boolean() == false);
    REQUIRE(reader.i32() == -12345);
    REQUIRE(reader.i32Be() == 54321);
    REQUIRE(reader.f32() == 3.14f);
    REQUIRE(reader.varuint() == 300);
    REQUIRE(reader.varint() == -150);
    REQUIRE(reader.string() == "Hello, Bedrock!");

    auto outUuid = reader.uuid();
    REQUIRE(outUuid == uuid);

    auto outVec = reader.vec3();
    REQUIRE(outVec.x == 1.5f);
    REQUIRE(outVec.y == 2.5f);
    REQUIRE(outVec.z == 3.5f);
}

TEST_CASE("BinaryReader out_of_range exception", "[binary_stream]") {
    std::vector<std::uint8_t> data = {1, 2};
    BinaryReader reader(data);
    REQUIRE(reader.u8() == 1);
    REQUIRE(reader.u8() == 2);
    REQUIRE_THROWS_AS(reader.u8(), std::out_of_range);
}

TEST_CASE("крайні числа читаються назад") {
    BinaryWriter w;
    constexpr std::array<std::int64_t, 6> SIGNED{0,
                                                 -1,
                                                 1,
                                                 std::numeric_limits<std::int32_t>::min(),
                                                 std::numeric_limits<std::int64_t>::min(),
                                                 std::numeric_limits<std::int64_t>::max()};
    for (const auto value : SIGNED) {
        w.varint(value);
    }
    w.varuint(std::numeric_limits<std::uint64_t>::max());
    w.le(std::uint64_t{0x0102030405060708});
    w.i32(std::numeric_limits<std::int32_t>::min());

    BinaryReader r{w.data()};
    for (const auto value : SIGNED) {
        CHECK(r.varint() == value);
    }
    CHECK(r.varuint() == std::numeric_limits<std::uint64_t>::max());
    CHECK(r.le<std::uint64_t>() == 0x0102030405060708);
    CHECK(r.i32() == std::numeric_limits<std::int32_t>::min());
    CHECK(r.remaining() == 0);
}

TEST_CASE("байти чисел саме такі, як у протоколі") {
    BinaryWriter w;
    w.varint(-1);  // zigzag: 1
    w.varint(1);   // zigzag: 2
    w.varuint(300);
    w.le(std::uint16_t{0x0102});
    w.i32Be(1);
    CHECK(w.data() == std::vector<std::uint8_t>{1, 2, 0xac, 0x02, 0x02, 0x01, 0, 0, 0, 1});

    w.clear();
    CHECK(w.data().empty());
    w.uuid({1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16});
    CHECK(w.data() == std::vector<std::uint8_t>{8, 7, 6, 5, 4, 3, 2, 1, 16, 15, 14, 13, 12, 11, 10, 9});
}

TEST_CASE("задовгий varint і рядок, довший за пакет, це помилка") {
    const std::vector<std::uint8_t> endless(11, 0xff);
    CHECK_THROWS_AS(BinaryReader{endless}.varuint(), std::out_of_range);
    const std::vector<std::uint8_t> tooBig{0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x02};
    CHECK_THROWS_AS(BinaryReader{tooBig}.varuint(), std::out_of_range);

    BinaryWriter w;
    w.varuint(std::numeric_limits<std::uint64_t>::max());  // «довжина» рядка
    w.u8('a');
    CHECK_THROWS_AS(BinaryReader{w.data()}.string(), std::out_of_range);
}
