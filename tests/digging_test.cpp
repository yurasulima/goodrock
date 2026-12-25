#include "game/Digging.hpp"

#include <catch2/catch_test_macros.hpp>

#include "core/BinaryStream.hpp"
#include "protocol/packets/InputActions.hpp"
#include "world/item/Items.hpp"

using namespace gc;

TEST_CASE("час копання рукою") {
    const auto types = world::vanillaBlocks();
    const auto ticks = [&](const world::BlockId& id) {
        return game::digTicks(*types.get<world::Mineable>(*types.find(id.hash)));
    };
    const auto mineable = [&](const world::BlockId& id) {
        return types.get<world::Mineable>(*types.find(id.hash)) != nullptr;
    };
    CHECK(ticks(world::blocks::DIRT) == 15);
    CHECK(ticks(world::blocks::GLASS) == 9);
    CHECK(ticks(world::blocks::OAK_LOG) == 60);
    CHECK(ticks(world::blocks::STONE) == 150);  // без кайла довго
    CHECK_FALSE(mineable(world::blocks::BEDROCK));
    CHECK_FALSE(mineable(world::blocks::AIR));
    CHECK_FALSE(mineable(world::blocks::WATER));
}

TEST_CASE("що випадає з блока") {
    const auto types = world::vanillaBlocks();
    const auto drop = [&](std::int32_t hash) { return world::dropOf(types, *types.find(hash)); };
    CHECK(drop(world::blocks::GRASS.hash)->block == world::blocks::DIRT.hash);
    CHECK(drop(world::blocks::OAK_LOG.hash)->block == world::blocks::OAK_LOG.hash);
    CHECK(drop(world::blocks::STONE.hash) == nullptr);  // потрібне кайло
    CHECK(drop(world::blocks::GLASS.hash) == nullptr);
    // лежача колода падає тим самим предметом
    CHECK(drop(world::blockHash("minecraft:oak_log", {{"pillar_axis", "x"}}))->block == world::blocks::OAK_LOG.hash);
}

TEST_CASE("дії копання читаються з пакета руху") {
    core::BinaryWriter w;
    w.varuint(2);  // прапорці
    w.varint(35);
    w.varint(3);
    w.varuint(1);
    w.varuint(0);
    w.varint(2);
    w.f32(0.f);
    w.f32(0.f);
    w.varuint(1000);
    w.vec3({0.f, 0.f, 0.f});
    w.boolean(false);  // кліку немає
    w.boolean(true);   // запит: копав предметом
    w.varint(-5);
    w.varuint(1);
    w.varuint(9);
    w.u8(11);
    w.varint(0);
    w.varint(0);
    w.i32(7);
    w.varuint(0);
    w.i32(0);
    w.boolean(true);  // дії з блоками
    w.varuint(2);
    w.varint(protocol::BlockAction::DESTROY);
    w.blockPos(-3, 15, 8);
    w.varint(1);
    w.varint(protocol::BlockAction::CONTINUE);
    w.blockPos(-4, 15, 8);
    w.varint(5);

    protocol::InputActions actions;
    core::BinaryReader r{w.data()};
    actions.read(r);
    REQUIRE(actions.request);
    CHECK(actions.request->id == -5);
    CHECK(actions.request->supported);
    REQUIRE(actions.blocks.size() == 2);
    CHECK(actions.blocks[0].action == protocol::BlockAction::DESTROY);
    CHECK(actions.blocks[0].x == -3);
    CHECK(actions.blocks[1].z == 8);
    CHECK(actions.blocks[1].face == 5);
}
