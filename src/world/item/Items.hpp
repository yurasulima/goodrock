#pragma once

#include <cstdint>
#include <stdexcept>
#include <string_view>

#include "ItemRegistry.hpp"
#include "VanillaItems.hpp"
#include "world/block/BlockRegistry.hpp"

namespace gc::world {
    // Реєстр предметів, один на всю програму: предмети в усіх світах однакові.
    // Створюється під час першого виклику, далі тільки читається, тому замок не потрібен
    const ItemRegistry& items();

    // номер предмета за ім'ям; помилка в імені не дасть зібрати проєкт
    consteval std::int16_t itemId(std::string_view name) {
        for (const auto& item : VANILLA_ITEMS) {
            if (item.name == name) {
                return item.id;
            }
        }
        throw std::invalid_argument("такого предмета немає");
    }

    // що випадає з блока, зламаного рукою; nullptr, якщо нічого
    // чи випаде щось, якщо копати цим інструментом; nullptr: рукою
    bool canHarvest(const Mineable& block, const Tool* tool);

    // що випадає з блока; nullptr, якщо нічого
    const Item* dropOf(const BlockRegistry& blocks, const Block& block, const Tool* tool);
}  // namespace gc::world
