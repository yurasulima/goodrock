#pragma once

#include <array>
#include <cstdint>

#include "world/block/Blocks.hpp"

namespace gc::world {
    // предмет, з якого ставиться блок; ім'я в них однакове
    // вкладка креативного меню, числа з протоколу
    enum class Category : std::uint8_t { CONSTRUCTION = 1, NATURE = 2 };

    // предмет, з якого ставиться блок; ім'я в них однакове
    struct Item {
        Block block;
        std::int16_t id;  // номер предмета в протоколі, з ванільного списку
        Category category = Category::CONSTRUCTION;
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
    };

    // nullptr, якщо такого предмета немає
    const Item* findItem(std::int16_t id);
    // що випадає з блока, зламаного рукою; nullptr, якщо нічого
    const Item* dropOf(const Block& block);
    // те, що лежить у швидких слотах 1..9
    inline constexpr std::array HOTBAR{
        Item{blocks::STONE, 1},
        Item{blocks::COBBLESTONE, 4},
        Item{blocks::DIRT, 3},
        Item{blocks::GRASS, 2},
        Item{blocks::SAND, 12},
        Item{blocks::OAK_LOG, 17},
        Item{blocks::OAK_PLANKS, 5},
        Item{blocks::GLASS, 20},
        Item{blocks::BEDROCK, 7},
    };
}