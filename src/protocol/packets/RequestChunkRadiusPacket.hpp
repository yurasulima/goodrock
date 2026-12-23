#pragma once

#include "Packet.hpp"

namespace gc::protocol {

    class RequestChunkRadiusPacket final : public Packet {
    public:
        PacketId id() const override { return PacketId::REQUEST_CHUNK_RADIUS; }

        void read(BinaryReader& reader) override {
            radius_ = static_cast<std::int32_t>(reader.varint());
            maxRadius_ = reader.u8();
        }

        void write(BinaryWriter& writer) const override {
            writer.varint(radius_);
            writer.u8(maxRadius_);
        }

        std::int32_t radius() const { return radius_; }

    private:
        std::int32_t radius_ = 0;
        std::uint8_t maxRadius_ = 0;
    };

}  // namespace gc::protocol