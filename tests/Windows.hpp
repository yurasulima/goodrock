#pragma once

#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <vector>

#include "Client.hpp"

// Запити вікон: перекласти предмет, закрити вікно, прочитати відповідь
namespace gc::test {
    struct Slot {
        int container, slot;
        std::int32_t stackId = -1;
    };

    inline void writeSlot(BinaryWriter& w, const Slot& slot) {
        w.u8(static_cast<std::uint8_t>(slot.container));
        w.boolean(false);
        w.u8(static_cast<std::uint8_t>(slot.slot));
        w.i32(slot.stackId);
    }

    // kind 1: перекласти count штук, 2: поміняти місцями, 3: викинути
    inline void request(Client& client, int kind, int count, const Slot& from, const Slot& to = {0, 0}) {
        BinaryWriter w;
        w.varuint(1);
        w.varint(-1);  // номер запиту
        w.varuint(1);
        w.varuint(static_cast<std::uint64_t>(kind));
        w.u8(static_cast<std::uint8_t>(kind));
        if (kind != 2) {
            w.u8(static_cast<std::uint8_t>(count));
        }
        writeSlot(w, from);
        if (kind == 3) {
            w.boolean(false);
        } else {
            writeSlot(w, to);
        }
        w.varuint(0);
        w.i32(0);
        client.send(PacketId::ITEM_STACK_REQUEST, w);
    }

    inline void closeWindow(Client& client, int window) {
        BinaryWriter w;
        w.u8(static_cast<std::uint8_t>(window));
        w.u8(0);
        w.boolean(false);
        client.send(PacketId::CONTAINER_CLOSE, w);
    }

    inline bool accepted(const std::vector<Received>& packets) {
        for (const auto& packet : packets) {
            if (packet.id == PacketId::ITEM_STACK_RESPONSE) {
                auto r = packet.reader();
                r.varuint();
                return r.u8() == 0;
            }
        }
        FAIL("відповіді немає");
        return false;
    }
}  // namespace gc::test
