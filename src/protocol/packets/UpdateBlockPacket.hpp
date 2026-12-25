#pragma once

#include "Packet.hpp"

namespace gc::protocol {
    class UpdateBlockPacket final : public OutboundPacket {
    public:
        UpdateBlockPacket(int x, int y, int z, std::int32_t block) : x_{x}, y_{y}, z_{z}, block_{block} {}
        PacketId id() const override {
            return PacketId::UPDATE_BLOCK;
        }
        void write(BinaryWriter& writer) const override {
            writer.blockPos(x_, y_, z_);
            writer.varuint(static_cast<std::uint32_t>(block_));  // хеш блока
            writer.varuint(2);  // прапорці: мережеве оновлення
            writer.varuint(0);  // шар
        }

    private:
        int x_, y_, z_;
        std::int32_t block_;
    };
}  // namespace gc::protocol
