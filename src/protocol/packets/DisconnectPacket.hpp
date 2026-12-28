#pragma once

#include <string_view>

#include "Packet.hpp"

namespace gc::protocol {
    // відключає клієнта і показує йому причину
    class DisconnectPacket final : public OutboundPacket {
    public:
        static constexpr int SERVER_FULL = 25;
        static constexpr int OTHER_LOCATION = 43;  // зайшли з іншого місця

        DisconnectPacket(int reason, std::string_view message) : reason_{reason}, message_{message} {}
        PacketId id() const override {
            return PacketId::DISCONNECT;
        }
        void write(BinaryWriter& writer) const override {
            writer.varint(reason_);
            writer.boolean(false);  // не ховати екран з повідомленням
            writer.string(message_);
            writer.string("");  // без відфільтрованої версії
        }

    private:
        int reason_;
        std::string_view message_;
    };
}  // namespace gc::protocol
