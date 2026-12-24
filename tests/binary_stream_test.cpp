#include <catch2/catch_test_macros.hpp>
#include "../src/core/BinaryStream.hpp"

 
using namespace gc::core;
TEST_CASE("BinaryStream serialization and deserialization", "[binary_stream]") {
    BinaryWriter writer;
    writer.u8(42);
    writer.boolean(true);
    writer.boolean(false);
    writer.i32(-12345);
    writer.i32_be(54321);
    writer.f32(3.14f);
    writer.varuint(300);
    writer.varint(-150);
    writer.string("Hello, Bedrock!");

    Uuid uuid = {1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16};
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
    REQUIRE(reader.i32_be() == 54321);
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
