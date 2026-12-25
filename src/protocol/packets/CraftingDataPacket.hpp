#pragma once

#include <cstdint>
#include <string_view>
#include <utility>
#include <vector>

#include "Packet.hpp"

namespace gc::protocol {
    struct RecipeEntry {
        int width = 1;
        int height = 1;
        std::vector<std::string_view> input;  // імена рядок за рядком, порожнє: клітинка пуста
        std::int16_t output = 0;
        std::uint16_t count = 1;
        std::int32_t block = 0;  // хеш блока, якщо виходить блок
    };

    // усі рецепти; номер рецепта: його місце в списку, з одиниці
    class CraftingDataPacket final : public OutboundPacket {
    public:
        explicit CraftingDataPacket(std::vector<RecipeEntry> recipes) : recipes_{std::move(recipes)} {}
        PacketId id() const override {
            return PacketId::CRAFTING_DATA;
        }
        void write(BinaryWriter& w) const override;

    private:
        std::vector<RecipeEntry> recipes_;
    };
}  // namespace gc::protocol
