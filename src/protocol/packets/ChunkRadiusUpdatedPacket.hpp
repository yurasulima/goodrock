#pragma once

#include "Packet.hpp"

namespace gc::protocol {

    class ChunkRadiusUpdatedPacket final : public OutboundPacket {
    public:
        explicit ChunkRadiusUpdatedPacket(std::int32_t radius) : radius_{radius} {}
        PacketId id() const override {
            return PacketId::CHUNK_RADIUS_UPDATED;
        }
        void write(BinaryWriter& writer) const override;

    private:
        std::int32_t radius_;
    };

}  // namespace gc::protocol
