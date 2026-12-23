#pragma once

#include "Packet.hpp"

namespace gc::protocol {

    class CreativeContentPacket final : public Packet {
    public:
        PacketId id() const override { return PacketId::CREATIVE_CONTENT; }
        void write(BinaryWriter& writer) const override;
    };

}  // namespace gc::protocol
