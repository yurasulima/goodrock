#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <vector>

#include "Client.hpp"
#include "game/PlayerData.hpp"
#include "protocol/packets/InputActions.hpp"
#include "protocol/packets/ItemActorPackets.hpp"
#include "protocol/packets/ItemStackRequestPacket.hpp"
#include "protocol/packets/NetworkSettingsPacket.hpp"
#include "world/item/Items.hpp"

using namespace gc;
using namespace gc::test;

namespace {
    constexpr int HOTBAR = 28;
    constexpr int CURSOR = 59;
    constexpr int CREATED = 60;

    void slot(BinaryWriter& w, int container, int index, int stackId = -1) {
        w.u8(static_cast<std::uint8_t>(container));
        w.boolean(false);
        w.u8(static_cast<std::uint8_t>(index));
        w.i32(stackId);
    }

    void action(BinaryWriter& w, int kind) {
        w.varuint(static_cast<std::uint64_t>(kind));
        w.u8(static_cast<std::uint8_t>(kind));
    }

    // кінець запиту: рядків немає
    void finish(BinaryWriter& w) {
        w.varuint(0);
        w.i32(0);
    }
}  // namespace

TEST_CASE("усі відомі дії інвентаря читаються з байтів") {
    using Type = protocol::StackAction::Type;
    BinaryWriter w;
    w.varuint(1);
    w.varint(-7);
    w.varuint(7);
    action(w, 0);  // взяти
    w.u8(3);
    slot(w, HOTBAR, 1);
    slot(w, CURSOR, 0);
    action(w, 2);  // поміняти
    slot(w, HOTBAR, 1);
    slot(w, HOTBAR, 2);
    action(w, 3);  // викинути
    w.u8(4);
    slot(w, HOTBAR, 5);
    w.boolean(false);
    action(w, 4);  // знищити
    w.u8(5);
    slot(w, HOTBAR, 6);
    action(w, 9);  // міцність: нас не цікавить
    w.varint(0);
    w.varint(1);
    w.i32(1);
    action(w, 12);  // з меню
    w.varuint(9);
    w.u8(1);
    action(w, 18);  // очікуваний результат: теж пропускаємо
    w.varuint(1);
    w.varuint(1);
    w.u8(1);
    w.string("minecraft:stone");
    w.varint(0);
    w.le(std::uint16_t{1});
    w.varuint(0);
    w.string("");
    w.u8(1);
    finish(w);

    BinaryReader r{w.data()};
    protocol::ItemStackRequestPacket packet;
    packet.read(r);
    CHECK(r.remaining() == 0);
    REQUIRE(packet.requests().size() == 1);
    const auto& request = packet.requests()[0];
    CHECK(request.supported);
    CHECK(request.id == -7);
    REQUIRE(request.actions.size() == 5);
    CHECK(request.actions[0].type == Type::MOVE);
    CHECK(request.actions[0].count == 3);
    CHECK(request.actions[0].to.container == CURSOR);
    CHECK(request.actions[1].type == Type::SWAP);
    CHECK(request.actions[1].to.slot == 2);
    CHECK(request.actions[2].type == Type::DROP);
    CHECK(request.actions[2].count == 4);
    CHECK(request.actions[3].type == Type::REMOVE);
    CHECK(request.actions[3].from.slot == 6);
    CHECK(request.actions[4].type == Type::CREATE);
    CHECK(request.actions[4].creativeId == 9);
}

TEST_CASE("клієнт бере предмет із меню, а обман сервер відхиляє") {
    server::Server server;
    Client client;
    client.join(server);
    client.take();
    // порядок меню може мінятися, а нам потрібен предмет, якого в слот влазить 64
    const auto stone = world::itemId("minecraft:stone");
    const auto& menu = world::items().all();
    const auto number = std::ranges::find(menu, stone, &world::Item::id) - menu.begin() + 1;

    BinaryWriter w;
    w.varuint(1);
    w.varint(-1);
    w.varuint(2);
    action(w, 12);
    w.varuint(static_cast<std::uint64_t>(number));
    w.u8(1);
    action(w, 1);
    w.u8(64);
    slot(w, CREATED, 50);
    slot(w, HOTBAR, 20);
    finish(w);
    client.send(PacketId::ITEM_STACK_REQUEST, w);
    server.tick();
    auto packets = client.take();
    CHECK(countOf(packets, PacketId::ITEM_STACK_RESPONSE) == 1);
    CHECK_FALSE(has(packets, PacketId::INVENTORY_CONTENT));
    CHECK(client.session->player().inventory().at(20).id == stone);
    CHECK(client.session->player().inventory().at(20).count == 64);

    BinaryWriter leftover;  // з меню взяли, але нікуди не поклали
    leftover.varuint(1);
    leftover.varint(-5);
    leftover.varuint(1);
    action(leftover, 12);
    leftover.varuint(1);
    leftover.u8(1);
    finish(leftover);
    client.send(PacketId::ITEM_STACK_REQUEST, leftover);
    server.tick();
    client.take();
    CHECK(client.session->player().inventory().at(game::Inventory::CREATED).empty());

    BinaryWriter cheat;
    cheat.varuint(1);
    cheat.varint(-3);
    cheat.varuint(1);
    action(cheat, 1);
    cheat.u8(200);  // стільки там немає
    slot(cheat, HOTBAR, 20);
    slot(cheat, HOTBAR, 21);
    finish(cheat);
    client.send(PacketId::ITEM_STACK_REQUEST, cheat);
    server.tick();
    packets = client.take();
    CHECK(countOf(packets, PacketId::ITEM_STACK_RESPONSE) == 1);
    CHECK(has(packets, PacketId::INVENTORY_CONTENT));  // показали, як є насправді
    CHECK(client.session->player().inventory().at(20).count == 64);
}

TEST_CASE("запит інвентаря й копання в одному пакеті руху читаються разом") {
    BinaryWriter w;
    w.varuint(2);  // прапорці
    w.varint(3);
    w.varint(40);
    w.varuint(1);
    w.varuint(0);
    w.varint(2);
    w.f32(0.f);
    w.f32(0.f);
    w.varuint(100);
    w.vec3({});
    w.boolean(false);
    w.boolean(true);
    w.varint(-9);
    w.varuint(0);
    finish(w);
    w.boolean(true);
    w.varuint(1);
    w.varint(protocol::BlockAction::CONTINUE);
    w.blockPos(-1, 15, 2);
    w.varint(4);

    BinaryReader r{w.data()};
    protocol::InputActions input;
    input.read(r);
    CHECK(r.remaining() == 0);
    REQUIRE(input.request);
    CHECK(input.request->id == -9);
    REQUIRE(input.blocks.size() == 1);
    CHECK(input.blocks[0].action == protocol::BlockAction::CONTINUE);
    CHECK(input.blocks[0].x == -1);
    CHECK(input.blocks[0].face == 4);
}

TEST_CASE("налаштування мережі: поріг стиснення й алгоритм") {
    BinaryWriter w;
    protocol::NetworkSettingsPacket{}.write(w);
    BinaryReader r{w.data()};
    CHECK(r.le<std::uint16_t>() == protocol::COMPRESSION_THRESHOLD);
    CHECK(r.le<std::uint16_t>() == 0);  // deflate
    CHECK(r.remaining() == 7);
}
