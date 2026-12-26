#pragma once

#include <cstdint>
#include <string_view>
#include <utility>
#include <vector>

#include "Packet.hpp"

namespace gc::protocol {
    struct RecipeIngredient {
        std::string_view name;  // порожнє: клітинка пуста
        bool isTag = false;     // це назва групи, а не предмета
    };

    struct RecipeEntry {
        int width = 0;  // 0: рецепт без форми
        int height = 0;
        std::vector<RecipeIngredient> input;  // рядок за рядком
        std::int16_t output = 0;
        std::uint16_t count = 1;
        std::int32_t block = 0;  // хеш блока, якщо виходить блок
        std::string_view station = "crafting_table";  // сітка в інвентарі теж сюди належить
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
        void writeRecipes(BinaryWriter& w, bool shaped) const;
        std::vector<RecipeEntry> recipes_;
    };
}  // namespace gc::protocol
