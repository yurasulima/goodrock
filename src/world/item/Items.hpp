#pragma once

#include <array>
#include <cstdint>
#include <stdexcept>
#include <string_view>

#include "world/block/BlockRegistry.hpp"
#include "world/block/Blocks.hpp"

namespace gc::world {
    // вкладка креативного меню, числа з протоколу
    enum class Category : std::uint8_t { CONSTRUCTION = 1, NATURE = 2, ITEMS = 4 };

    struct Item {
        // предмет, з якого ставиться блок; ім'я в них однакове
        constexpr Item(const BlockId& placed, std::int16_t id, Category category = Category::CONSTRUCTION)
            : name{placed.name}, id{id}, category{category}, block{placed.hash} {}
        // звичайний предмет, поставити його не можна
        constexpr Item(std::string_view name, std::int16_t id, Category category = Category::ITEMS)
            : name{name}, id{id}, category{category} {}

        std::string_view name;
        std::int16_t id;  // номер предмета в протоколі, з ванільного списку
        Category category;
        std::int32_t block = 0;  // хеш блока; 0: це не блок
    };

    // усі предмети в порядку меню; перші дев'ять гравець отримує на старті
    inline constexpr std::array ITEMS{
            Item{blocks::STONE, 1, Category::NATURE},
            Item{blocks::COBBLESTONE, 4},
            Item{blocks::DIRT, 3, Category::NATURE},
            Item{blocks::GRASS, 2, Category::NATURE},
            Item{blocks::SAND, 12, Category::NATURE},
            Item{blocks::OAK_LOG, 17, Category::NATURE},
            Item{blocks::OAK_PLANKS, 5},
            Item{blocks::GLASS, 20},
            Item{blocks::BEDROCK, 7, Category::NATURE},

            Item{blocks::STONE_BRICKS, 98},
            Item{blocks::BRICKS, 45},
            Item{blocks::SMOOTH_STONE, -183},
            Item{blocks::MOSSY_COBBLESTONE, 48},
            Item{blocks::BIRCH_PLANKS, -740},
            Item{blocks::SPRUCE_PLANKS, -739},
            Item{blocks::BOOKSHELF, 47},
            Item{blocks::WHITE_WOOL, 35},
            Item{blocks::RED_WOOL, -556},
            Item{blocks::BLUE_WOOL, -563},
            Item{blocks::GOLD_BLOCK, 41},
            Item{blocks::IRON_BLOCK, 42},
            Item{blocks::DIAMOND_BLOCK, 57},
            Item{blocks::GLOWSTONE, 89},
            Item{blocks::SEA_LANTERN, 169},
            Item{blocks::GRAVEL, 13, Category::NATURE},
            Item{blocks::CLAY, 82, Category::NATURE},
            Item{blocks::SNOW, 80, Category::NATURE},
            Item{blocks::OBSIDIAN, 49, Category::NATURE},
            Item{blocks::NETHERRACK, 87, Category::NATURE},
            Item{blocks::CRAFTING_TABLE, 58},
            Item{"minecraft:stick", 323},
    };

    // номер предмета за ім'ям; помилка в імені не дасть зібрати проєкт
    consteval std::int16_t itemId(std::string_view name) {
        for (const auto& item : ITEMS) {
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
