#pragma once

#include <cstdint>
#include <utility>
#include <vector>

#include "Packet.hpp"

namespace gc::protocol {
    struct CreativeItem {
        std::int16_t id = 0;
        std::int32_t block = 0;     // хеш блока, який ставить предмет
        std::uint8_t category = 1;  // вкладка: 1 будівництво, 2 природа, 3 спорядження, 4 предмети
    };

    // вміст креативного меню; номер предмета в ньому: його місце в списку, з одиниці
    class CreativeContentPacket final : public OutboundPacket {
    public:
        explicit CreativeContentPacket(std::vector<CreativeItem> items) : items_{std::move(items)} {}
        PacketId id() const override {
            return PacketId::CREATIVE_CONTENT;
        }
        void write(BinaryWriter& w) const override;

    private:
        std::vector<CreativeItem> items_;
    };
}  // namespace gc::protocol
