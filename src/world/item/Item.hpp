#pragma once

#include <cstdint>
#include <string_view>

#include "world/block/Blocks.hpp"

namespace gc::world {
    // вкладка креативного меню, числа з протоколу
    enum class Category : std::uint8_t { CONSTRUCTION = 1, NATURE = 2, ITEMS = 4 };

    struct Item {
        std::string_view name;
        std::int16_t id;  // номер предмета в протоколі, з ванільного списку
        Category category;
        std::int32_t block = 0;  // хеш блока, який ставить предмет; 0: це не блок
    };
}  // namespace gc::world
