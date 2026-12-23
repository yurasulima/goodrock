#pragma once

#include "Packet.hpp"

namespace gc::protocol {

    class ResourcePackClientResponsePacket final : public Packet {
    public:
        enum class Status : std::uint32_t {
            NONE = 0,
            SEND_PACKS = 2,
            COMPLETED = 3,
        };

        PacketId id() const override { return PacketId::RESOURCE_PACK_CLIENT_RESPONSE; }

        void read(BinaryReader& reader) override {
            status_ = static_cast<Status>(reader.varuint());
        }

        void write(BinaryWriter& writer) const override {
            writer.varuint(static_cast<std::uint32_t>(status_));
        }

        Status status() const { return status_; }

    private:
        Status status_ = Status::NONE;
    };

}  // namespace gc::protocol