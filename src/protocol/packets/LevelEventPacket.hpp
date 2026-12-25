#pragma once

#include "Packet.hpp"

namespace gc::protocol {
    // ефект у точці світу: тріщини, частинки, звуки
    class LevelEventPacket final : public OutboundPacket {
    public:
        static constexpr int BLOCK_DESTROYED = 2001;  // частинки й звук; дані: хеш блока
        static constexpr int START_CRACKS = 3600;     // дані: 65535 / тіків до кінця
        static constexpr int STOP_CRACKS = 3601;
        static constexpr int DIG_PARTICLES = 3603;  // + номер грані; дані: хеш блока

        LevelEventPacket(int event, Vec3 position, std::int32_t data)
            : event_{event}, position_{position}, data_{data} {}
        PacketId id() const override {
            return PacketId::LEVEL_EVENT;
        }

        void write(BinaryWriter& w) const override {
            w.varint(event_);
            w.vec3(position_);
            w.varint(data_);
        }

    private:
        int event_;
        Vec3 position_;
        std::int32_t data_;
    };
}  // namespace gc::protocol
