#pragma once

#include <cstdint>
#include <span>

#include "Packet.hpp"
#include "protocol/GameRule.hpp"
namespace gc::protocol {
    class StartGamePacket final : public OutboundPacket {
    public:
        StartGamePacket(Vec3 position, float pitch, float yaw, int gameMode, std::int64_t time,
                        std::span<const GameRule> rules)
            : position_{position}, pitch_{pitch}, yaw_{yaw}, gameMode_{gameMode}, time_{time}, rules_{rules} {}

        PacketId id() const override {
            return PacketId::START_GAME;
        }

        void write(BinaryWriter& w) const override;

    private:
        Vec3 position_;
        float pitch_;
        float yaw_;
        int gameMode_;
        std::int64_t time_;  // котра година у світі
        std::span<const GameRule> rules_;
    };
}  // namespace gc::protocol
