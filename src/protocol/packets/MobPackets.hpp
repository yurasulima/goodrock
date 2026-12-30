#pragma once

#include <cstdint>

#include "Packet.hpp"

namespace gc::protocol {
    // моб загорівся або погас
    class ActorFirePacket final : public OutboundPacket {
    public:
        ActorFirePacket(std::uint64_t actor, bool onFire) : actor_{actor}, onFire_{onFire} {}
        PacketId id() const override {
            return PacketId::SET_ACTOR_DATA;
        }

        void write(BinaryWriter& w) const override {
            constexpr std::uint8_t INT64 = 7;
            w.varuint(actor_);
            w.varuint(1);      // одне поле metadata
            w.varuint(0);      // ключ: прапорці
            w.varuint(INT64);  // тип клієнт чекає двічі
            w.u8(INT64);
            w.varint(onFire_ ? 1 : 0);  // найменший біт: горить
            w.varuint(0);               // int properties
            w.varuint(0);               // float properties
            w.varuint(0);               // tick
        }

    private:
        std::uint64_t actor_;
        bool onFire_;
    };

    // штовхає самого гравця: рухає себе клієнт, тож сервер лише каже, з якою швидкістю він полетів
    class PushPlayerPacket final : public OutboundPacket {
    public:
        explicit PushPlayerPacket(Vec3 velocity) : velocity_{velocity} {}
        PacketId id() const override {
            return PacketId::SET_ACTOR_MOTION;
        }

        void write(BinaryWriter& w) const override {
            w.varuint(1);  // runtime id: сам гравець
            w.vec3(velocity_);  // блоків за тік
            w.varuint(0);  // tick
        }

    private:
        Vec3 velocity_;
    };
}  // namespace gc::protocol
