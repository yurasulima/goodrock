#pragma once

#include "Packet.hpp"

namespace gc::protocol {

    class ResourcePacksInfoPacket final : public OutboundPacket {
    public:
        PacketId id() const override {
            return PacketId::RESOURCE_PACKS_INFO;
        }
        void write(BinaryWriter& writer) const override;
    };

}  // namespace gc::protocol
