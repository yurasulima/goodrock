#pragma once

#include "Packet.hpp"

namespace gc::protocol {

    class ItemRegistryPacket final : public OutboundPacket {
    public:
        PacketId id() const override {
            return PacketId::ITEM_REGISTRY;
        }
        void write(BinaryWriter& writer) const override;
    };

}  // namespace gc::protocol
