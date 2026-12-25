#pragma once

#include "Packet.hpp"
#include <span>

#include "Packet.hpp"
#include "protocol/GameRule.hpp"
namespace gc::protocol {
    class StartGamePacket final : public OutboundPacket {
    public:
        StartGamePacket(Vec3 position, float pitch, float yaw, int gameMode, std::span<const GameRule> rules)
      : position_{position}, pitch_{pitch}, yaw_{yaw}, gameMode_{gameMode}, rules_{rules} {
        }

        PacketId id() const override {
            return PacketId::START_GAME;
        }

        void write(BinaryWriter &w) const override;

    private:
        Vec3 position_;
        float pitch_;
        float yaw_;
        int gameMode_;
        std::span<const GameRule> rules_;
    };
} // namespace gc::protocol
