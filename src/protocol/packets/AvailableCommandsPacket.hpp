#pragma once

#include <map>
#include <string>

#include "Packet.hpp"
#include "command/Command.hpp"

namespace gc::protocol {
    // які команди є на сервері: з цього клієнт робить підказки, коли гравець пише "/"
    class AvailableCommandsPacket final : public OutboundPacket {
    public:
        explicit AvailableCommandsPacket(const std::map<std::string, command::Command>& commands)
            : commands_{commands} {}
        PacketId id() const override {
            return PacketId::AVAILABLE_COMMANDS;
        }
        void write(BinaryWriter& writer) const override;

    private:
        const std::map<std::string, command::Command>& commands_;
    };
}  // namespace gc::protocol