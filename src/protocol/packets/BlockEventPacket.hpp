#pragma once

#include "Packet.hpp"

namespace gc::protocol {
    // кришка скрині: відкривається або закривається в усіх на очах
    class BlockEventPacket final : public OutboundPacket {
    public:
        BlockEventPacket(int x, int y, int z, bool open) : x_{x}, y_{y}, z_{z}, open_{open} {}
        PacketId id() const override {
            return PacketId::BLOCK_EVENT;
        }
        void write(BinaryWriter& w) const override {
            w.blockPos(x_, y_, z_);
            w.varint(1);  // подія скрині
            w.varint(open_ ? 1 : 0);
        }

    private:
        int x_, y_, z_;
        bool open_;
    };
}  // namespace gc::protocol