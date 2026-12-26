#pragma once

#include <cstdint>

#include "Packet.hpp"

namespace gc::protocol {
    // дозволяє клієнту показати його власний інвентар
    // дозволяє клієнту показати вікно: власний інвентар, верстак тощо
    class ContainerOpenPacket final : public OutboundPacket {
    public:
        static constexpr std::uint8_t INVENTORY = 0xff;  // тип вікна

        ContainerOpenPacket(std::uint8_t window, std::uint8_t type, int x, int y, int z)
            : window_{window}, type_{type}, x_{x}, y_{y}, z_{z} {}
        PacketId id() const override {
            return PacketId::CONTAINER_OPEN;
        }
        void write(BinaryWriter& w) const override {
            w.u8(window_);
            w.u8(type_);
            w.blockPos(x_, y_, z_);
            w.varint(-1);  // не належить жодній сутності
        }

    private:
        std::uint8_t window_, type_;
        int x_, y_, z_;
    };

    class ContainerClosePacket final : public OutboundPacket {
    public:
        // byServer: вікно закриває сервер, а не гравець
        ContainerClosePacket(std::uint8_t window, std::uint8_t type, bool byServer = false)
            : window_{window}, type_{type}, byServer_{byServer} {}
        PacketId id() const override {
            return PacketId::CONTAINER_CLOSE;
        }
        void write(BinaryWriter& w) const override {
            w.u8(window_);
            w.u8(type_);
            w.boolean(byServer_);
        }

    private:
        std::uint8_t window_, type_;
        bool byServer_;
    };
}  // namespace gc::protocol
