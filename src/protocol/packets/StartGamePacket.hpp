#pragma once

#include "Packet.hpp"

namespace gc::protocol {

    class StartGamePacket final : public OutboundPacket {
    public:
        PacketId id() const override {
            return PacketId::START_GAME;
        }
        void write(BinaryWriter& w) const override;
    };

}  // namespace gc::protocol
