#pragma once

#include "Packet.hpp"

namespace gc::protocol {
    class MoveActorAbsolutePacket final : public OutboundPacket {
    public:
        MoveActorAbsolutePacket(std::uint64_t id, Vec3 position) : entityId_{id}, position_{position} {}
        PacketId id() const override { return PacketId::MOVE_ACTOR_ABSOLUTE; }
        void write(BinaryWriter& writer) const override {
            writer.varuint(entityId_);
            writer.u8(1);  // прапорці: на землі
            writer.vec3(position_);
            writer.u8(0);  // pitch
            writer.u8(0);  // yaw
            writer.u8(0);  // head yaw
        }

    private:
        std::uint64_t entityId_;
        Vec3 position_;
    };
}