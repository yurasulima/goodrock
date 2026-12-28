#pragma once

#include <cstdint>
#include <string_view>
#include <vector>

#include "ItemRegistry.hpp"
#include "world/block/BlockRegistry.hpp"

namespace gc::world {
    // Реєстр предметів, один на всю програму: предмети в усіх світах однакові.
    // Створюється під час першого виклику, далі тільки читається, тому замок не потрібен
    const ItemRegistry& items();

    // що лежить у креативному меню, у тому самому порядку: клієнт називає предмет його місцем тут
    const std::vector<const Item*>& creativeMenu();

    // номер предмета за ім'ям; std::logic_error, якщо такого предмета немає
    std::int16_t itemId(std::string_view name);

    // чи випаде щось, якщо копати цим інструментом; nullptr: рукою
    bool canHarvest(const Mineable& block, const Tool* tool);

    // що випадає з блока; nullptr, якщо нічого
    const Item* dropOf(const BlockRegistry& blocks, const Block& block, const Tool* tool);
}  // namespace gc::world
