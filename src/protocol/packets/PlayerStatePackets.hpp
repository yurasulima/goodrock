#pragma once

#include <limits>

#include "Packet.hpp"

namespace gc::protocol {
    class SetPlayerFlagsPacket final : public OutboundPacket {
    public:
        PacketId id() const override {
            return PacketId::SET_ACTOR_DATA;
        }
        void write(BinaryWriter& w) const override {
            constexpr std::uint64_t FLAGS = (1ull << 35)     // дихає
                                            | (1ull << 48)   // колізія
                                            | (1ull << 49);  // гравітація
            w.varuint(1);                                    // runtime id: сам гравець
            w.varuint(1);                                    // одне поле metadata
            w.varuint(0);                                    // ключ: прапорці
            w.varuint(7);                                    // тип: int64
            w.u8(7);
            w.varint(static_cast<std::int64_t>(FLAGS));
            w.varuint(0);  // int properties
            w.varuint(0);  // float properties
            w.varuint(0);  // tick
        }
    };

    class UpdateMovementPacket final : public OutboundPacket {
    public:
        PacketId id() const override {
            return PacketId::UPDATE_ATTRIBUTES;
        }
        void write(BinaryWriter& w) const override {
            constexpr float MAX = std::numeric_limits<float>::max();
            w.varuint(1);  // runtime id
            w.varuint(1);  // один атрибут
            w.f32(0.f);    // min
            w.f32(MAX);    // max
            w.f32(0.1f);   // поточна швидкість
            w.f32(0.f);    // default min
            w.f32(MAX);    // default max
            w.f32(0.1f);   // default
            w.string("minecraft:movement");
            w.varuint(0);  // модифікатори
            w.varuint(0);  // tick
        }
    };
}  // namespace gc::protocol
