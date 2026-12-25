#pragma once

#include <cstdint>
#include <string_view>

#include "ItemRegistry.hpp"

// Предмети, які ядро вже вміє, у порядку креативного меню: ім'я, номер у протоколі, вкладка.
// Решту властивостей вони отримують компонентами в Items.cpp, а решта предметів чекає в data/items.json
namespace gc::world {
    struct VanillaItem {
        std::string_view name;
        std::int16_t id;
        Category category;
    };

    inline constexpr VanillaItem VANILLA_ITEMS[]{
            // ці дев'ять гравець отримує на старті
            {"minecraft:stone", 1, Category::NATURE},
            {"minecraft:cobblestone", 4, Category::CONSTRUCTION},
            {"minecraft:dirt", 3, Category::NATURE},
            {"minecraft:grass_block", 2, Category::NATURE},
            {"minecraft:sand", 12, Category::NATURE},
            {"minecraft:oak_log", 17, Category::NATURE},
            {"minecraft:oak_planks", 5, Category::CONSTRUCTION},
            {"minecraft:glass", 20, Category::CONSTRUCTION},
            {"minecraft:bedrock", 7, Category::NATURE},

            {"minecraft:stone_bricks", 98, Category::CONSTRUCTION},
            {"minecraft:brick_block", 45, Category::CONSTRUCTION},
            {"minecraft:smooth_stone", -183, Category::CONSTRUCTION},
            {"minecraft:mossy_cobblestone", 48, Category::CONSTRUCTION},
            {"minecraft:birch_planks", -740, Category::CONSTRUCTION},
            {"minecraft:spruce_planks", -739, Category::CONSTRUCTION},
            {"minecraft:bookshelf", 47, Category::ITEMS},
            {"minecraft:white_wool", 35, Category::CONSTRUCTION},
            {"minecraft:red_wool", -556, Category::CONSTRUCTION},
            {"minecraft:blue_wool", -563, Category::CONSTRUCTION},
            {"minecraft:gold_block", 41, Category::CONSTRUCTION},
            {"minecraft:iron_block", 42, Category::CONSTRUCTION},
            {"minecraft:diamond_block", 57, Category::CONSTRUCTION},
            {"minecraft:glowstone", 89, Category::ITEMS},
            {"minecraft:sea_lantern", 169, Category::ITEMS},
            {"minecraft:gravel", 13, Category::NATURE},
            {"minecraft:clay", 82, Category::NATURE},
            {"minecraft:snow", 80, Category::NATURE},
            {"minecraft:obsidian", 49, Category::NATURE},
            {"minecraft:netherrack", 87, Category::NATURE},
            {"minecraft:crafting_table", 58, Category::ITEMS},
            {"minecraft:wooden_door", 362, Category::CONSTRUCTION},
            {"minecraft:trapdoor", 96, Category::CONSTRUCTION},

            {"minecraft:iron_sword", 309, Category::EQUIPMENT},
            {"minecraft:iron_pickaxe", 299, Category::EQUIPMENT},
            {"minecraft:bow", 302, Category::EQUIPMENT},
            {"minecraft:elytra", 574, Category::EQUIPMENT},
            {"minecraft:stick", 323, Category::ITEMS},
    };
}  // namespace gc::world
