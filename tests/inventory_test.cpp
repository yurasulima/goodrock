#include <catch2/catch_test_macros.hpp>

#include "protocol/packets/InventoryTransactionPacket.hpp"

using namespace gc::protocol;

TEST_CASE("клац по блоку читається") {
    BinaryWriter w;
    w.varint(0);       // request id
    w.boolean(false);  // старих слотів немає
    w.varuint(2);      // тип: використання предмета
    w.varuint(0);      // дій з інвентарем немає
    w.varint(0);       // клац по блоку
    w.u8(1);
    w.blockPos(10, 15, -3);
    w.u8(1);           // верхня грань
    w.varint(2);       // слот

    BinaryReader reader{w.data()};
    InventoryTransactionPacket packet;
    packet.read(reader);

    REQUIRE(packet.click());
    CHECK(packet.click()->z == -3);
    CHECK(packet.click()->face == 1);
    CHECK(packet.click()->slot == 2);
}