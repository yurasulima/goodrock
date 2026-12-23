#pragma once

#include "Packet.hpp"

namespace gc::protocol {

    class ResourcePackStackPacket final : public OutboundPacket {
    public:
        PacketId id() const override {
            return PacketId::RESOURCE_PACK_STACK;
        }
        void write(BinaryWriter& writer) const override;
    };

}  // namespace gc::protocol
