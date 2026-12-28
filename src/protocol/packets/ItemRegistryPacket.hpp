#pragma once

#include <cstdint>
#include <string_view>
#include <utility>
#include <vector>

#include "Packet.hpp"

namespace gc::protocol {

    struct ItemEntry {
        std::string_view name;
        std::int16_t id;
        std::string_view crop = {};  // що виростає з насіння; порожньо: це не насіння
        int nutrition = 0;  // скільки голоду втамовує; 0: це не їжа
        float saturation = 0.f;
    };

    // каже клієнту, який номер у якого предмета
    class ItemRegistryPacket final : public OutboundPacket {
    public:
        explicit ItemRegistryPacket(std::vector<ItemEntry> items) : items_{std::move(items)} {}
        PacketId id() const override {
            return PacketId::ITEM_REGISTRY;
        }
        void write(BinaryWriter& writer) const override;

    private:
        static void writeFood(BinaryWriter& writer, int nutrition, float saturation);
        static void writeSeed(BinaryWriter& writer, std::string_view crop);
        std::vector<ItemEntry> items_;
    };
}  // namespace gc::protocol
