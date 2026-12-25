#pragma once

#include "Packet.hpp"

namespace gc::protocol {
    class StartGamePacket final : public OutboundPacket {
    public:
        StartGamePacket(Vec3 position, float pitch, float yaw) : position_{position}, pitch_{pitch}, yaw_{yaw} {
        }

        PacketId id() const override {
            return PacketId::START_GAME;
        }

        void write(BinaryWriter &w) const override;

    private:
        Vec3 position_;
        float pitch_;
        float yaw_;
    };
} // namespace gc::protocol
