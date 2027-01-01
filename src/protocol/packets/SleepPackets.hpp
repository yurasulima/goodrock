#pragma once

#include <cstdint>
#include <optional>

#include "Packet.hpp"
#include "core/Types.hpp"

namespace gc::protocol {
    // гравець ліг у ліжко (bed це узголів'я) або вже встав (bed порожній)
    class SleepPacket final : public OutboundPacket {
    public:
        SleepPacket(std::uint64_t actor, std::optional<core::BlockPos> bed) : actor_{actor}, bed_{bed} {}
        PacketId id() const override {
            return PacketId::SET_ACTOR_DATA;
        }

        void write(BinaryWriter& w) const override {
            constexpr std::uint8_t BYTE_TYPE = 0;
            constexpr std::uint8_t BLOCK_POS_TYPE = 6;
            constexpr std::uint8_t SLEEPING = 2;
            const auto at = bed_.value_or(core::BlockPos{0, 0, 0});
            w.varuint(actor_);
            w.varuint(2);          // два поля metadata
            w.varuint(26);         // ключ: прапорці гравця
            w.varuint(BYTE_TYPE);  // тип клієнт чекає двічі
            w.u8(BYTE_TYPE);
            w.u8(bed_ ? SLEEPING : std::uint8_t{0});
            w.varuint(28);  // ключ: де ліжко
            w.varuint(BLOCK_POS_TYPE);
            w.u8(BLOCK_POS_TYPE);
            w.blockPos(at.x, at.y, at.z);
            w.varuint(0);  // int properties
            w.varuint(0);  // float properties
            w.varuint(0);  // tick
        }

    private:
        std::uint64_t actor_;
        std::optional<core::BlockPos> bed_;
    };

    // гравець підводиться: без цього клієнт лишає його лежати
    class WakeUpPacket final : public OutboundPacket {
    public:
        explicit WakeUpPacket(std::uint64_t actor) : actor_{actor} {}
        PacketId id() const override {
            return PacketId::ANIMATE;
        }

        void write(BinaryWriter& w) const override {
            constexpr std::uint8_t STOP_SLEEP = 3;
            w.u8(STOP_SLEEP);
            w.varuint(actor_);
            w.f32(0.f);        // дані: цій дії не потрібні
            w.boolean(false);  // без причини помаху
            w.u8(0);           // рука
        }

    private:
        std::uint64_t actor_;
    };
}  // namespace gc::protocol