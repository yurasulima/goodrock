#pragma once

#include "Packet.hpp"
#include "protocol/Constants.hpp"

namespace gc::protocol {
    // повертає гравця туди, де він є для сервера
    class MovePlayerPacket final : public OutboundPacket {
    public:
        MovePlayerPacket(Vec3 feet, float pitch, float yaw, float headYaw)
            : feet_{feet}, pitch_{pitch}, yaw_{yaw}, headYaw_{headYaw} {}
        PacketId id() const override {
            return PacketId::MOVE_PLAYER;
        }

        void write(BinaryWriter& w) const override {
            w.varuint(1);                                      // runtime id: сам гравець
            w.vec3({feet_.x, feet_.y + EYE_HEIGHT, feet_.z});  // клієнт чекає позицію очей
            w.f32(pitch_);
            w.f32(yaw_);
            w.f32(headYaw_);
            w.u8(2);           // режим: телепорт
            w.boolean(false);  // на землі
            w.varuint(0);      // ні на кому не їде
            w.boolean(true);   // далі дані телепорту
            w.i32(0);          // причина: невідома
            w.i32(0);          // тип сутності-джерела
            w.varuint(0);      // tick
        }

    private:
        Vec3 feet_;
        float pitch_;
        float yaw_;
        float headYaw_;
    };
}  // namespace gc::protocol
