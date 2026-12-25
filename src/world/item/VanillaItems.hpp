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

            // люки
            {"minecraft:trapdoor", 96, Category::CONSTRUCTION},
            {"minecraft:spruce_trapdoor", -149, Category::CONSTRUCTION},
            {"minecraft:birch_trapdoor", -146, Category::CONSTRUCTION},
            {"minecraft:jungle_trapdoor", -148, Category::CONSTRUCTION},
            {"minecraft:acacia_trapdoor", -145, Category::CONSTRUCTION},
            {"minecraft:dark_oak_trapdoor", -147, Category::CONSTRUCTION},
            {"minecraft:mangrove_trapdoor", -496, Category::CONSTRUCTION},
            {"minecraft:poplar_trapdoor", -1139, Category::CONSTRUCTION},
            {"minecraft:cherry_trapdoor", -543, Category::CONSTRUCTION},
            {"minecraft:pale_oak_trapdoor", -1002, Category::CONSTRUCTION},
            {"minecraft:bamboo_trapdoor", -520, Category::CONSTRUCTION},
            {"minecraft:iron_trapdoor", 167, Category::CONSTRUCTION},
            {"minecraft:crimson_trapdoor", -246, Category::CONSTRUCTION},
            {"minecraft:warped_trapdoor", -247, Category::CONSTRUCTION},
            {"minecraft:copper_trapdoor", -792, Category::CONSTRUCTION},
            {"minecraft:exposed_copper_trapdoor", -793, Category::CONSTRUCTION},
            {"minecraft:weathered_copper_trapdoor", -794, Category::CONSTRUCTION},
            {"minecraft:oxidized_copper_trapdoor", -795, Category::CONSTRUCTION},
            {"minecraft:waxed_copper_trapdoor", -796, Category::CONSTRUCTION},
            {"minecraft:waxed_exposed_copper_trapdoor", -797, Category::CONSTRUCTION},
            {"minecraft:waxed_weathered_copper_trapdoor", -798, Category::CONSTRUCTION},
            {"minecraft:waxed_oxidized_copper_trapdoor", -799, Category::CONSTRUCTION},

            // колоди
            {"minecraft:stripped_oak_log", -10, Category::NATURE},
            {"minecraft:spruce_log", -569, Category::NATURE},
            {"minecraft:stripped_spruce_log", -5, Category::NATURE},
            {"minecraft:birch_log", -570, Category::NATURE},
            {"minecraft:stripped_birch_log", -6, Category::NATURE},
            {"minecraft:jungle_log", -571, Category::NATURE},
            {"minecraft:stripped_jungle_log", -7, Category::NATURE},
            {"minecraft:acacia_log", 162, Category::NATURE},
            {"minecraft:stripped_acacia_log", -8, Category::NATURE},
            {"minecraft:dark_oak_log", -572, Category::NATURE},
            {"minecraft:stripped_dark_oak_log", -9, Category::NATURE},
            {"minecraft:mangrove_log", -484, Category::NATURE},
            {"minecraft:stripped_mangrove_log", -485, Category::NATURE},
            {"minecraft:poplar_log", -1132, Category::NATURE},
            {"minecraft:stripped_poplar_log", -1131, Category::NATURE},
            {"minecraft:cherry_log", -536, Category::NATURE},
            {"minecraft:stripped_cherry_log", -535, Category::NATURE},
            {"minecraft:pale_oak_log", -995, Category::NATURE},
            {"minecraft:stripped_pale_oak_log", -994, Category::NATURE},
            {"minecraft:crimson_stem", -225, Category::NATURE},
            {"minecraft:stripped_crimson_stem", -240, Category::NATURE},
            {"minecraft:warped_stem", -226, Category::NATURE},
            {"minecraft:stripped_warped_stem", -241, Category::NATURE},
            {"minecraft:oak_wood", -212, Category::NATURE},
            {"minecraft:stripped_oak_wood", -819, Category::NATURE},
            {"minecraft:spruce_wood", -814, Category::NATURE},
            {"minecraft:stripped_spruce_wood", -820, Category::NATURE},
            {"minecraft:birch_wood", -815, Category::NATURE},
            {"minecraft:stripped_birch_wood", -821, Category::NATURE},
            {"minecraft:jungle_wood", -816, Category::NATURE},
            {"minecraft:stripped_jungle_wood", -822, Category::NATURE},
            {"minecraft:acacia_wood", -817, Category::NATURE},
            {"minecraft:stripped_acacia_wood", -823, Category::NATURE},
            {"minecraft:dark_oak_wood", -818, Category::NATURE},
            {"minecraft:stripped_dark_oak_wood", -824, Category::NATURE},
            {"minecraft:mangrove_wood", -497, Category::NATURE},
            {"minecraft:stripped_mangrove_wood", -498, Category::NATURE},
            {"minecraft:poplar_wood", -1142, Category::NATURE},
            {"minecraft:stripped_poplar_wood", -1141, Category::NATURE},
            {"minecraft:cherry_wood", -546, Category::NATURE},
            {"minecraft:stripped_cherry_wood", -545, Category::NATURE},
            {"minecraft:pale_oak_wood", -1005, Category::NATURE},
            {"minecraft:stripped_pale_oak_wood", -1004, Category::NATURE},
            {"minecraft:crimson_hyphae", -299, Category::NATURE},
            {"minecraft:stripped_crimson_hyphae", -300, Category::NATURE},
            {"minecraft:warped_hyphae", -298, Category::NATURE},
            {"minecraft:stripped_warped_hyphae", -301, Category::NATURE},
            {"minecraft:bamboo_block", -527, Category::NATURE},
            {"minecraft:stripped_bamboo_block", -528, Category::NATURE},

            {"minecraft:iron_sword", 309, Category::EQUIPMENT},
            {"minecraft:iron_pickaxe", 299, Category::EQUIPMENT},
            {"minecraft:bow", 302, Category::EQUIPMENT},
            {"minecraft:elytra", 574, Category::EQUIPMENT},
            {"minecraft:stick", 323, Category::ITEMS},
    };
}  // namespace gc::world
