#pragma once

#include "Packet.hpp"

namespace gc::protocol {

    class NetworkChunkPublisherUpdatePacket final : public Packet {
    public:
        NetworkChunkPublisherUpdatePacket(std::int32_t x, std::int32_t y, std::int32_t z,
                                          std::uint32_t blockRadius)
            : x_{x}, y_{y}, z_{z}, blockRadius_{blockRadius} {}
        PacketId id() const override { return PacketId::NETWORK_CHUNK_PUBLISHER_UPDATE; }
        void write(BinaryWriter& writer) const override;
    private:
        std::int32_t x_;
        std::int32_t y_;
        std::int32_t z_;
        std::uint32_t blockRadius_;

    };

}  // namespace gc::protocol
