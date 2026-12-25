#pragma once

#include <cstdint>

#include "Packet.hpp"

namespace gc::protocol {
    // дозволяє клієнту показати його власний інвентар
    class OpenInventoryPacket final : public OutboundPacket {
    public:
        OpenInventoryPacket(int x, int y, int z) : x_{x}, y_{y}, z_{z} {}
        PacketId id() const override {
            return PacketId::CONTAINER_OPEN;
        }
        void write(BinaryWriter& w) const override {
            w.u8(0);     // вікно: інвентар гравця
            w.u8(0xff);  // тип: інвентар
            w.blockPos(x_, y_, z_);
            w.varint(-1);  // не належить жодній сутності
        }

    private:
        int x_, y_, z_;
    };

    class ContainerClosePacket final : public OutboundPacket {
    public:
        ContainerClosePacket(std::uint8_t window, std::uint8_t type) : window_{window}, type_{type} {}
        PacketId id() const override {
            return PacketId::CONTAINER_CLOSE;
        }
        void write(BinaryWriter& w) const override {
            w.u8(window_);
            w.u8(type_);
            w.boolean(false);  // закрив клієнт, а не сервер
        }

    private:
        std::uint8_t window_, type_;
    };
}  // namespace gc::protocol
