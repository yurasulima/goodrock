#include <array>
#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "protocol/Constants.hpp"
#include "protocol/GameRule.hpp"
#include "protocol/ItemStack.hpp"
#include "protocol/Types.hpp"
#include "protocol/packets/ChunkRadiusUpdatedPacket.hpp"
#include "protocol/packets/CreativeContentPacket.hpp"
#include "protocol/packets/ItemStackRequestPacket.hpp"
#include "protocol/packets/ItemStackResponsePacket.hpp"
#include "protocol/packets/MoveActorAbsolutePacket.hpp"
#include "protocol/packets/MovePlayerPacket.hpp"
#include "protocol/packets/PlayStatusPacket.hpp"
#include "protocol/packets/ResourcePackStackPacket.hpp"
#include "protocol/packets/ResourcePacksInfoPacket.hpp"
#include "protocol/packets/UpdateBlockPacket.hpp"
#include "protocol/packets/VoxelShapesPacket.hpp"

using namespace gc::protocol;

TEST_CASE("PlayStatusPacket serialization", "[packets]") {
    PlayStatusPacket packet(PlayStatusPacket::Status::LOGIN_SUCCESS);
    BinaryWriter writer;
    packet.write(writer);
    auto data = writer.data();
    REQUIRE(data.size() == 4);

    BinaryReader reader(data);
    REQUIRE(reader.i32Be() == static_cast<std::int32_t>(PlayStatusPacket::Status::LOGIN_SUCCESS));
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
    // не обов'язкові, 0 паків, версія гри, 0 експериментів, не вмикались, байт editor-паків
    std::vector<std::uint8_t> expected{0, 0, static_cast<std::uint8_t>(GAME_VERSION.size())};
    expected.insert(expected.end(), GAME_VERSION.begin(), GAME_VERSION.end());
    expected.insert(expected.end(), {0, 0, 0, 0, 0, 0});
    CHECK(writer.data() == expected);
}

TEST_CASE("CreativeContentPacket serialization", "[packets]") {
    CreativeContentPacket packet{std::vector<CreativeItem>{}};
    BinaryWriter writer;
    packet.write(writer);
    REQUIRE(packet.id() == PacketId::CREATIVE_CONTENT);
}

namespace {
    std::vector<std::uint8_t> bytesOf(const OutboundPacket& packet) {
        BinaryWriter w;
        packet.write(w);
        return w.data();
    }
}  // namespace

TEST_CASE("VoxelShapes: кожна форма ціла, імена вказують на наявні форми") {
    const auto bytes = bytesOf(VoxelShapesPacket{});
    BinaryReader r{bytes};
    const auto shapes = r.varuint();
    CHECK(shapes == 287);
    for (std::uint64_t i = 0; i < shapes; ++i) {
        const std::array<std::size_t, 3> size{r.u8(), r.u8(), r.u8()};
        const auto cells = size[0] * size[1] * size[2];
        CHECK(r.bytes(r.varuint()).size() == (cells + 7) / 8);  // біт на клітинку
        for (const auto count : size) {
            const auto edges = r.varuint();
            CHECK(edges == count + 1);
            float last = -1.f;
            for (std::uint64_t edge = 0; edge < edges; ++edge) {
                const auto at = r.f32();
                CHECK(at > last);
                last = at;
            }
        }
    }
    const auto names = r.varuint();
    CHECK(names == 220);
    for (std::uint64_t i = 0; i < names; ++i) {
        CHECK(r.string().starts_with("minecraft:"));
        CHECK(r.le<std::uint16_t>() < shapes);
    }
    CHECK(r.le<std::uint16_t>() == 0);
    CHECK(r.remaining() == 0);
}

TEST_CASE("UpdateBlock: координати, хеш, прапорці, шар") {
    CHECK(bytesOf(UpdateBlockPacket{1, -2, 3, 5}) == std::vector<std::uint8_t>{2, 3, 6, 5, 2, 0});
}

TEST_CASE("від'ємний хеш блока пишеться як беззнаковий") {
    CHECK(bytesOf(UpdateBlockPacket{0, 0, 0, -1}) ==
          std::vector<std::uint8_t>{0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0x0f, 2, 0});
}

TEST_CASE("MovePlayer шле позицію очей, а не ніг") {
    const auto bytes = bytesOf(MovePlayerPacket{{1.f, 16.f, 3.f}, 10.f, 20.f, 30.f});
    BinaryReader r{bytes};
    CHECK(r.varuint() == 1);
    const auto eyes = r.vec3();
    CHECK(eyes.x == 1.f);
    CHECK(eyes.y == 16.f + EYE_HEIGHT);
    CHECK(eyes.z == 3.f);
    CHECK(r.f32() == 10.f);
    CHECK(r.f32() == 20.f);
    CHECK(r.f32() == 30.f);
}

TEST_CASE("MoveActorAbsolute: кути йдуть у порядку pitch, yaw, head yaw") {
    const auto bytes = bytesOf(MoveActorAbsolutePacket{7, {}, 1, 2, 3});
    REQUIRE(bytes.size() == 1 + 1 + 12 + 3);
    CHECK(std::vector(bytes.end() - 3, bytes.end()) == std::vector<std::uint8_t>{1, 2, 3});
    const auto same = bytesOf(MoveActorAbsolutePacket{7, {}, 9});  // моб: голова як тіло
    CHECK(std::vector(same.end() - 3, same.end()) == std::vector<std::uint8_t>{0, 9, 9});
}

TEST_CASE("порожній стак пишеться коротко, без номера й даних") {
    BinaryWriter w;
    writeStack(w, {});
    CHECK(w.data() == std::vector<std::uint8_t>(8, 0));
}

TEST_CASE("правила гри: тип значення пишеться перед ним") {
    constexpr std::array RULES{GameRule{.name = "a", .value = true}, GameRule{.name = "b", .value = 7u},
                               GameRule{.name = "c", .value = 0.5f}};
    BinaryWriter w;
    writeGameRules(w, RULES);
    BinaryReader r{w.data()};
    CHECK(r.varuint() == 3);
    CHECK(r.string() == "a");
    r.boolean();
    CHECK(r.varuint() == 1);
    CHECK(r.boolean());
    CHECK(r.string() == "b");
    r.boolean();
    CHECK(r.varuint() == 2);
    CHECK(r.le<std::uint32_t>() == 7);
    CHECK(r.string() == "c");
    r.boolean();
    CHECK(r.varuint() == 3);
    CHECK(r.f32() == 0.5f);
    CHECK(r.remaining() == 0);
}

TEST_CASE("відмова на запит інвентаря не містить змін") {
    StackResponse response{.id = -3, .ok = false, .changed = {{29, {{5, {.count = 1, .stackId = 9}}}}}};
    CHECK(bytesOf(ItemStackResponsePacket{response}) == std::vector<std::uint8_t>{1, 1, 5, 0});
    response.ok = true;
    CHECK(bytesOf(ItemStackResponsePacket{response}).size() > 4);
}

TEST_CASE("невідома дія робить запит інвентаря непідтримуваним") {
    BinaryWriter w;
    w.varuint(2);   // два запити
    w.varint(-1);   // номер
    w.varuint(1);   // одна дія
    w.varuint(77);  // такої немає
    w.u8(77);
    BinaryReader r{w.data()};
    ItemStackRequestPacket packet;
    packet.read(r);
    REQUIRE(packet.requests().size() == 1);
    CHECK(packet.requests()[0].id == -1);
    CHECK_FALSE(packet.requests()[0].supported);
}

TEST_CASE("зношеність предмета їде в NBT") {
    BinaryWriter w;
    writeStack(w, {.id = 299, .stackId = 5, .count = 1, .damage = 300});
    BinaryReader r{w.data()};
    CHECK(r.le<std::uint16_t>() == 299);
    CHECK(r.le<std::uint16_t>() == 1);
    r.varuint();
    CHECK(r.boolean());
    CHECK(r.varint() == 5);
    r.varuint();
    // байти з NBT у little-endian: {Damage: 300}
    const std::vector<std::uint8_t> expected{0xff, 0xff, 1,   10,  0,   0, 3,  6, 0, 'D', 'a', 'm', 'a', 'g',
                                             'e',  44,   1,   0,   0,   0, 0,  0, 0, 0,   0,   0,   0,   0};
    CHECK(r.string() == std::string(expected.begin(), expected.end()));
    CHECK(r.remaining() == 0);
}
