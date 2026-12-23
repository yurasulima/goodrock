#pragma once

#include "Packet.hpp"

namespace gc::protocol {
    class MoveActorAbsolutePacket final : public OutboundPacket {
    public:
        MoveActorAbsolutePacket(std::uint64_t id, Vec3 position, std::uint8_t yaw) : entityId_{id}, position_{position}, yaw_{yaw} {}
        PacketId id() const override { return PacketId::MOVE_ACTOR_ABSOLUTE; }
        void write(BinaryWriter& writer) const override {
            writer.varuint(entityId_);
            writer.u8(1);  // прапорці: на землі
            writer.vec3(position_);
            writer.u8(0);  // pitch
            writer.u8(yaw_);  // yaw
            writer.u8(yaw_);  // head yaw
        }

    private:
        std::uint64_t entityId_;
        Vec3 position_;
        std::uint8_t yaw_;
    };
}