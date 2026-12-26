#pragma once

#include <cstdint>

#include "Packet.hpp"

namespace gc::protocol {
    // число, яке малює вікно: вогник і стрілка печі
    class ContainerDataPacket final : public OutboundPacket {
    public:
        enum class Key : std::uint8_t {
            COOKED = 0,      // скільки тіків предмет уже плавиться
            BURN_LEFT = 1,   // скільки ще горітиме паливо
            BURN_TOTAL = 2,  // скільки воно горить усього
        };

        ContainerDataPacket(std::uint8_t window, Key key, int value) : window_{window}, key_{key}, value_{value} {}
        PacketId id() const override {
            return PacketId::CONTAINER_SET_DATA;
        }
        void write(BinaryWriter& w) const override {
            w.u8(window_);
            w.varint(static_cast<int>(key_));
            w.varint(value_);
        }

    private:
        std::uint8_t window_;
        Key key_;
        int value_;
    };
}  // namespace gc::protocol
