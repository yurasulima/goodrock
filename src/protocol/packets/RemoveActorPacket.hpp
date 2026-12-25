#pragma once

#include "Packet.hpp"

namespace gc::protocol {
    class RemoveActorPacket final : public OutboundPacket {
    public:
        explicit RemoveActorPacket(std::uint64_t id) : entityId_{id} {}
        PacketId id() const override {
            return PacketId::REMOVE_ACTOR;
        }
        void write(BinaryWriter& writer) const override {
            writer.varint(static_cast<std::int64_t>(entityId_));  // unique id
        }

    private:
        std::uint64_t entityId_;
    };
}  // namespace gc::protocol
