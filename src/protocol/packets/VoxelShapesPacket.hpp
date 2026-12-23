#pragma once

#include "Packet.hpp"

namespace gc::protocol {

    class VoxelShapesPacket final : public OutboundPacket {
    public:
        PacketId id() const override {
            return PacketId::VOXEL_SHAPES;
        }
        void write(BinaryWriter& writer) const override;
    };

}  // namespace gc::protocol
