#pragma once

#include "Packet.hpp"

namespace gc::protocol {
    class MoveActorAbsolutePacket final : public OutboundPacket {
    public:
        MoveActorAbsolutePacket(std::uint64_t id, Vec3 position, std::uint8_t yaw)
            : MoveActorAbsolutePacket(id, position, 0, yaw, yaw) {}
        MoveActorAbsolutePacket(std::uint64_t id, Vec3 position, std::uint8_t pitch, std::uint8_t yaw,
                                std::uint8_t headYaw)
            : entityId_{id}, position_{position}, pitch_{pitch}, yaw_{yaw}, headYaw_{headYaw} {}
        PacketId id() const override {
            return PacketId::MOVE_ACTOR_ABSOLUTE;
        }
        void write(BinaryWriter& writer) const override {
            writer.varuint(entityId_);
            writer.u8(1);  // прапорці: на землі
            writer.vec3(position_);
            writer.u8(pitch_);
            writer.u8(yaw_);
            writer.u8(headYaw_);
        }

    private:
        std::uint64_t entityId_;
        Vec3 position_;
        std::uint8_t pitch_;
        std::uint8_t yaw_;
        std::uint8_t headYaw_;
    };
}  // namespace gc::protocol
