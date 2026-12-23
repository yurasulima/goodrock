#pragma once
#include "Packet.hpp"

namespace gc::protocol {

    class PlayStatusPacket final : public OutboundPacket {
    public:
        enum class Status : uint32_t {
            LOGIN_SUCCESS = 0,
            PLAYER_SPAWN = 3,
        };

        explicit PlayStatusPacket(Status status) : status_(status) {};
        PacketId id() const override {
            return PacketId::PLAY_STATUS;
        }
        void write(BinaryWriter& writer) const override;

    private:
        Status status_;
    };

}  // namespace gc::protocol
