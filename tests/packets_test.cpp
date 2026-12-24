#include <catch2/catch_test_macros.hpp>

#include "protocol/Types.hpp"
#include "protocol/packets/PlayStatusPacket.hpp"
#include "protocol/packets/ChunkRadiusUpdatedPacket.hpp"
#include "protocol/packets/ResourcePacksInfoPacket.hpp"
#include "protocol/packets/ResourcePackStackPacket.hpp"
#include "protocol/packets/CreativeContentPacket.hpp"

using namespace gc::protocol;

TEST_CASE("PlayStatusPacket serialization", "[packets]") {
    PlayStatusPacket packet(PlayStatusPacket::Status::LOGIN_SUCCESS);
    BinaryWriter writer;
    packet.write(writer);
    auto data = writer.data();
    REQUIRE(data.size() == 4);

    BinaryReader reader(data);
    REQUIRE(reader.i32_be() == static_cast<std::int32_t>(PlayStatusPacket::Status::LOGIN_SUCCESS));
}

TEST_CASE("ChunkRadiusUpdatedPacket serialization", "[packets]") {
    ChunkRadiusUpdatedPacket packet(16);
    BinaryWriter writer;
    packet.write(writer);
    REQUIRE(packet.id() == PacketId::CHUNK_RADIUS_UPDATED);
    REQUIRE(!writer.data().empty());
}

TEST_CASE("ResourcePacksInfoPacket serialization", "[packets]") {
    ResourcePacksInfoPacket packet;
    BinaryWriter writer;
    packet.write(writer);
    REQUIRE(packet.id() == PacketId::RESOURCE_PACKS_INFO);
}

TEST_CASE("ResourcePackStackPacket serialization", "[packets]") {
    ResourcePackStackPacket packet;
    BinaryWriter writer;
    packet.write(writer);
    REQUIRE(packet.id() == PacketId::RESOURCE_PACK_STACK);
}

TEST_CASE("CreativeContentPacket serialization", "[packets]") {
    CreativeContentPacket packet{std::vector<CreativeItem>{}};
    BinaryWriter writer;
    packet.write(writer);
    REQUIRE(packet.id() == PacketId::CREATIVE_CONTENT);
}
