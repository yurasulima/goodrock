#pragma once

#include <cstdint>
#include <stdexcept>
#include <string_view>
#include <vector>

#include "Item.hpp"
#include "VanillaItems.hpp"
#include "world/block/BlockRegistry.hpp"

namespace gc::world {
    // Усі предмети в порядку меню. Це VANILLA_ITEMS, де вже відомо, який блок ставить предмет;
    // заповнюється до main, далі тільки читається
    extern const std::vector<Item> ITEMS;

    // номер предмета за ім'ям; помилка в імені не дасть зібрати проєкт
    consteval std::int16_t itemId(std::string_view name) {
        for (const auto& item : VANILLA_ITEMS) {
            if (item.name == name) {
                return item.id;
            }
        }
        throw std::invalid_argument("такого предмета немає");
    }

    // nullptr, якщо такого предмета немає
    const Item* findItem(std::int16_t id);

    // що випадає з блока, зламаного рукою; nullptr, якщо нічого
    const Item* dropOf(const BlockRegistry& blocks, const Block& block);
}  // namespace gc::world
