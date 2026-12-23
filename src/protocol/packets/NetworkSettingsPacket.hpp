#pragma once

#include "Packet.hpp"

namespace gc::protocol {

    class NetworkSettingsPacket final : public OutboundPacket {
    public:
        PacketId id() const override {
            return PacketId::NETWORK_SETTINGS;
        }
        void write(BinaryWriter& writer) const override;
    };

}  // namespace gc::protocol
