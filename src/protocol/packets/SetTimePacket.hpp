#pragma once

#include <cstdint>

#include "Packet.hpp"

namespace gc::protocol {
    // Котра година у світі. Далі клієнт рухає сонце сам, тому пакет потрібен лише зрідка, для звірки
    class SetTimePacket final : public OutboundPacket {
    public:
        explicit SetTimePacket(std::int64_t time) : time_{time} {}

        PacketId id() const override {
            return PacketId::SET_TIME;
        }

        void write(BinaryWriter& w) const override {
            w.varint(time_);
        }

    private:
        std::int64_t time_;
    };
}  // namespace gc::protocol
