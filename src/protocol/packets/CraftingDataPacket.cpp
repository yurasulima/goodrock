#include "CraftingDataPacket.hpp"

#include <string>

#include "protocol/ItemStack.hpp"

namespace gc::protocol {
    namespace {
        void writeIngredient(BinaryWriter& w, std::string_view name) {
            if (name.empty()) {
                w.varuint(0);  // порожня клітинка
                w.varint(32767);
                w.varint(0);
                return;
            }
            w.varuint(1);
            w.string("name");  // шукаємо предмет за ім'ям
            w.string(name);
            w.varint(0);  // metadata
            w.varint(1);  // кількість
        }
    }  // namespace

    void CraftingDataPacket::write(BinaryWriter& w) const {
        w.varuint(recipes_.size());
        std::uint32_t number = 1;
        for (const auto& recipe : recipes_) {
            w.string("goodcore:" + std::to_string(number));
            w.varint(recipe.width);
            w.varint(recipe.height);
            w.varuint(recipe.input.size());
            for (const auto name : recipe.input) {
                writeIngredient(w, name);
            }
            w.varuint(1);  // один результат
            writeItem(w, recipe.output, recipe.count, recipe.block);
            w.uuid({});
            w.string("crafting_table");  // сітка в інвентарі теж сюди належить
            w.varint(0);                 // пріоритет
            w.boolean(true);             // дзеркальний теж підходить
            w.boolean(false);            // відкритий одразу
            w.varuint(number++);
        }
        // без форми, особливі, фарбування, дві хімії, кування, оздоблення, зілля, пляшки, матеріали
        for (int empty = 0; empty < 10; ++empty) {
            w.varuint(0);
        }
        w.boolean(true);  // забути старі рецепти
    }
}  // namespace gc::protocol
