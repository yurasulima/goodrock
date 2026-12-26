#include "CraftingDataPacket.hpp"
#include <algorithm>
#include <string>

#include "protocol/ItemStack.hpp"

namespace gc::protocol {
    namespace {        void writeIngredient(BinaryWriter& w, const RecipeIngredient& ingredient) {
            if (ingredient.name.empty()) {
                w.varuint(0);  // порожня клітинка
                w.varint(32767);
                w.varint(0);
                return;
            }
            w.varuint(1);
            w.string(ingredient.isTag ? "item_tag" : "name");  // група чи один предмет
            w.string(ingredient.name);
            w.varint(ingredient.isTag ? 32767 : 0);  // metadata, для групи будь-яка
            w.varint(1);                             // кількість
        }
    }  // namespace

    void CraftingDataPacket::write(BinaryWriter& w) const {
        writeRecipes(w, true);
        writeRecipes(w, false);
        // особливі, фарбування, дві хімії, кування, оздоблення, зілля, пляшки, матеріали
        for (int empty = 0; empty < 9; ++empty) {
            w.varuint(0);
        }
        w.boolean(true);  // забути старі рецепти
    }

    // нумерація в обох списків спільна
    void CraftingDataPacket::writeRecipes(BinaryWriter& w, bool shaped) const {
        const auto matches = [&](const RecipeEntry& recipe) { return (recipe.width > 0) == shaped; };
        w.varuint(std::ranges::count_if(recipes_, matches));
        std::uint32_t number = 0;
        for (const auto& recipe : recipes_) {
            ++number;
            if (!matches(recipe)) {
                continue;
            }
            w.string("goodcore:" + std::to_string(number));
            if (shaped) {
                w.varint(recipe.width);
                w.varint(recipe.height);
            }
            w.varuint(recipe.input.size());
            for (const auto& ingredient : recipe.input) {
                writeIngredient(w, ingredient);
            }
            w.varuint(1);  // один результат
            writeItem(w, recipe.output, recipe.count, recipe.block);
            w.uuid({});
            w.string("crafting_table");  // сітка в інвентарі теж сюди належить
            w.varint(0);                 // пріоритет
            if (shaped) {
                w.boolean(true);  // дзеркальний теж підходить
            }
            w.boolean(false);  // відкритий одразу
            w.varuint(number);
        }
    }
}  // namespace gc::protocol