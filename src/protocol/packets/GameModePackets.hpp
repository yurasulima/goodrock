#pragma once

#include "Packet.hpp"

namespace gc::protocol {
    // перемикає режим гри в клієнті
    class SetPlayerGameTypePacket final : public OutboundPacket {
    public:
        explicit SetPlayerGameTypePacket(int mode) : mode_{mode} {}
        PacketId id() const override {
            return PacketId::SET_PLAYER_GAME_TYPE;
        }
        void write(BinaryWriter& w) const override {
            w.varint(mode_);
        }

    private:
        int mode_;
    };

    // що гравцеві дозволено робити
    class UpdateAbilitiesPacket final : public OutboundPacket {
    public:
        explicit UpdateAbilitiesPacket(bool creative) : creative_{creative} {}
        PacketId id() const override {
            return PacketId::UPDATE_ABILITIES;
        }

        void write(BinaryWriter& w) const override {
            // кожна здібність це один біт
            constexpr std::uint32_t BASE = (1u << 0)          // ставити блоки
                                           | (1u << 1)        // ламати
                                           | (1u << 2)        // двері й кнопки
                                           | (1u << 3)        // відкривати скрині
                                           | (1u << 4)        // бити гравців
                                           | (1u << 5);       // бити мобів
            constexpr std::uint32_t CREATIVE = (1u << 8)      // невразливість
                                               | (1u << 10)   // може літати
                                               | (1u << 11);  // ламає миттєво
            constexpr std::uint32_t ALL = (1u << 20) - 1;

            w.le(std::uint64_t{1});  // сам гравець
            w.u8(1);                 // права: member
            w.u8(0);                 // права на команди
            w.varuint(1);            // один шар
            w.le(std::uint16_t{1});  // базовий
            w.le(ALL);               // які здібності задаємо
            w.le(creative_ ? BASE | CREATIVE : BASE);
            w.f32(0.05f);  // швидкість польоту
            w.f32(1.f);    // вертикальна
            w.f32(0.1f);   // ходьба
        }

    private:
        bool creative_;
    };
}  // namespace gc::protocol
