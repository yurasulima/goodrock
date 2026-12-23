#pragma once

#include "Packet.hpp"

namespace gc::protocol {

    class JigsawStructureDataPacket final : public OutboundPacket {
    public:
        PacketId id() const override {
            return PacketId::JIGSAW_STRUCTURE_DATA;
        }
        void write(BinaryWriter& writer) const override;
    };

}  // namespace gc::protocol
