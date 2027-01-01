#include "Items.hpp"

#include <stdexcept>
#include <string>

namespace gc::world {
    // Предмети, які ядро вже вміє, у порядку креативного меню: ім'я, номер у протоколі, вкладка, компоненти.
    // Решта предметів чекає в data/items.json
    ItemRegistry vanillaItems() {
        ItemRegistry registry;

        registry.add("minecraft:golden_apple", 258, Category::NATURE, Food{.nutrition = 4, .saturation = 1.2f});
        registry.add("minecraft:enchanted_golden_apple", 259, Category::NATURE, Food{.nutrition = 4, .saturation = 1.2f});
        registry.add("minecraft:mushroom_stew", 260, Category::EQUIPMENT, MaxStack{1}, Food{.nutrition = 6, .saturation = 0.6f});
        registry.add("minecraft:porkchop", 262, Category::NATURE, Food{.nutrition = 3, .saturation = 0.3f});
        registry.add("minecraft:cooked_porkchop", 263, Category::EQUIPMENT, Food{.nutrition = 8, .saturation = 0.8f});
        registry.add("minecraft:cod", 264, Category::NATURE, Food{.nutrition = 2, .saturation = 0.1f});
        registry.add("minecraft:salmon", 265, Category::NATURE, Food{.nutrition = 2, .saturation = 0.1f});
        registry.add("minecraft:tropical_fish", 266, Category::NATURE, Food{.nutrition = 1, .saturation = 0.1f});
        registry.add("minecraft:pufferfish", 267, Category::NATURE, Food{.nutrition = 1, .saturation = 0.1f});
        registry.add("minecraft:cooked_cod", 268, Category::EQUIPMENT, Food{.nutrition = 5, .saturation = 0.6f});
        registry.add("minecraft:cooked_salmon", 269, Category::EQUIPMENT, Food{.nutrition = 6, .saturation = 0.8f});
        registry.add("minecraft:dried_kelp", 270, Category::EQUIPMENT, Food{.nutrition = 1, .saturation = 0.3f});
        registry.add("minecraft:cookie", 271, Category::EQUIPMENT, Food{.nutrition = 2, .saturation = 0.1f});
        registry.add("minecraft:melon_slice", 272, Category::NATURE, Food{.nutrition = 2, .saturation = 0.3f});
        registry.add("minecraft:beef", 273, Category::NATURE, Food{.nutrition = 3, .saturation = 0.3f});
        registry.add("minecraft:cooked_beef", 274, Category::EQUIPMENT, Food{.nutrition = 8, .saturation = 0.8f});
        registry.add("minecraft:chicken", 275, Category::NATURE, Food{.nutrition = 2, .saturation = 0.3f});
        registry.add("minecraft:cooked_chicken", 276, Category::EQUIPMENT, Food{.nutrition = 6, .saturation = 0.6f});
        registry.add("minecraft:baked_potato", 281, Category::EQUIPMENT, Food{.nutrition = 5, .saturation = 0.6f});
        registry.add("minecraft:poisonous_potato", 282, Category::NATURE, Food{.nutrition = 2, .saturation = 0.3f});
        registry.add("minecraft:golden_carrot", 283, Category::NATURE, Food{.nutrition = 6, .saturation = 1.2f});
        registry.add("minecraft:pumpkin_pie", 284, Category::EQUIPMENT, Food{.nutrition = 8, .saturation = 0.3f});
        registry.add("minecraft:beetroot", 285, Category::NATURE, Food{.nutrition = 1, .saturation = 0.6f});
        registry.add("minecraft:beetroot_soup", 286, Category::EQUIPMENT, MaxStack{1}, Food{.nutrition = 6, .saturation = 0.6f});
        registry.add("minecraft:sweet_berries", 287, Category::NATURE, Food{.nutrition = 2, .saturation = 0.1f}, Plants{"minecraft:sweet_berry_bush"});
        registry.add("minecraft:rabbit", 288, Category::NATURE, Food{.nutrition = 3, .saturation = 0.3f});
        registry.add("minecraft:cooked_rabbit", 289, Category::EQUIPMENT, Food{.nutrition = 5, .saturation = 0.6f});
        registry.add("minecraft:rabbit_stew", 290, Category::EQUIPMENT, MaxStack{1}, Food{.nutrition = 12, .saturation = 0.6f});
        registry.add("minecraft:cake", 420, Category::EQUIPMENT, Food{.nutrition = 14, .saturation = 0.4f});
        registry.add("minecraft:chorus_fruit", 568, Category::NATURE, Food{.nutrition = 4, .saturation = 0.6f});
        registry.add("minecraft:suspicious_stew", 602, Category::EQUIPMENT, MaxStack{1}, Food{.nutrition = 6, .saturation = 0.6f});
        registry.add("minecraft:honey_bottle", 604, Category::ITEMS, MaxStack{16}, Food{.nutrition = 6, .saturation = 0.2f});
        registry.add("minecraft:apple", 887, Category::NATURE, Food{.nutrition = 4, .saturation = 0.3f});
        registry.add("minecraft:glow_berries", 888, Category::NATURE, Food{.nutrition = 2, .saturation = 0.1f}, Plants{"minecraft:cave_vines"});

        registry.add("minecraft:gold_nugget", 429, Category::ITEMS);
        registry.add("minecraft:iron_nugget", 579, Category::ITEMS);
        registry.add("minecraft:copper_nugget", 758, Category::ITEMS);
        registry.add("minecraft:honeycomb", 603, Category::ITEMS);
        registry.add("minecraft:bowl", 324, Category::ITEMS);
        registry.add("minecraft:sugar", 419, Category::NATURE);
        registry.add("minecraft:egg", 393, Category::NATURE, MaxStack{16});
        registry.add("minecraft:cocoa_beans", 415, Category::NATURE);
        registry.add("minecraft:red_mushroom", 40, Category::NATURE);
        registry.add("minecraft:brown_mushroom", 39, Category::NATURE);
        registry.add("minecraft:pumpkin", 86, Category::NATURE);
        registry.add("minecraft:kelp", 385, Category::NATURE);

        registry.add("minecraft:iron_chain", -286, Category::ITEMS);
        registry.add("minecraft:copper_chain", -1074, Category::ITEMS);
        registry.add("minecraft:exposed_copper_chain", -1075, Category::ITEMS);
        registry.add("minecraft:weathered_copper_chain", -1076, Category::ITEMS);
        registry.add("minecraft:oxidized_copper_chain", -1077, Category::ITEMS);
        registry.add("minecraft:waxed_copper_chain", -1078, Category::ITEMS);
        registry.add("minecraft:waxed_exposed_copper_chain", -1079, Category::ITEMS);
        registry.add("minecraft:waxed_weathered_copper_chain", -1080, Category::ITEMS);
        registry.add("minecraft:waxed_oxidized_copper_chain", -1081, Category::ITEMS);

        registry.add("minecraft:oak_slab", 158, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:spruce_slab", -804, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:birch_slab", -805, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:jungle_slab", -806, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:acacia_slab", -807, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:dark_oak_slab", -808, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:cobblestone_slab", -873, Category::CONSTRUCTION);
        registry.add("minecraft:normal_stone_slab", -899, Category::CONSTRUCTION);
        registry.add("minecraft:smooth_stone_slab", 44, Category::CONSTRUCTION);
        registry.add("minecraft:mossy_cobblestone_slab", -888, Category::CONSTRUCTION);
        registry.add("minecraft:stone_brick_slab", -875, Category::CONSTRUCTION);
        registry.add("minecraft:brick_slab", -874, Category::CONSTRUCTION);
        registry.add("minecraft:sandstone_slab", -872, Category::CONSTRUCTION);
        registry.add("minecraft:cobbled_deepslate_slab", -380, Category::CONSTRUCTION);
        registry.add("minecraft:white_wool_slab", -1165, Category::CONSTRUCTION);
        registry.add("minecraft:red_wool_slab", -1170, Category::CONSTRUCTION);
        registry.add("minecraft:blue_wool_slab", -1177, Category::CONSTRUCTION);
        registry.add("minecraft:oak_stairs", 53, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:spruce_stairs", 134, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:birch_stairs", 135, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:jungle_stairs", 136, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:acacia_stairs", 163, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:dark_oak_stairs", 164, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:mangrove_stairs", -488, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:poplar_stairs", -1137, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:cherry_stairs", -541, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:pale_oak_stairs", -1000, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:bamboo_stairs", -512, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:bamboo_mosaic_stairs", -523, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:crimson_stairs", -254, Category::CONSTRUCTION);
        registry.add("minecraft:warped_stairs", -255, Category::CONSTRUCTION);
        registry.add("minecraft:stone_stairs", 67, Category::CONSTRUCTION);
        registry.add("minecraft:normal_stone_stairs", -180, Category::CONSTRUCTION);
        registry.add("minecraft:mossy_cobblestone_stairs", -179, Category::CONSTRUCTION);
        registry.add("minecraft:stone_brick_stairs", 109, Category::CONSTRUCTION);
        registry.add("minecraft:brick_stairs", 108, Category::CONSTRUCTION);
        registry.add("minecraft:sandstone_stairs", 128, Category::CONSTRUCTION);
        registry.add("minecraft:cobbled_deepslate_stairs", -381, Category::CONSTRUCTION);
        registry.add("minecraft:white_wool_stairs", -1150, Category::CONSTRUCTION);
        registry.add("minecraft:light_gray_wool_stairs", -1159, Category::CONSTRUCTION);
        registry.add("minecraft:gray_wool_stairs", -1158, Category::CONSTRUCTION);
        registry.add("minecraft:black_wool_stairs", -1164, Category::CONSTRUCTION);
        registry.add("minecraft:brown_wool_stairs", -1163, Category::CONSTRUCTION);
        registry.add("minecraft:red_wool_stairs", -1149, Category::CONSTRUCTION);
        registry.add("minecraft:orange_wool_stairs", -1152, Category::CONSTRUCTION);
        registry.add("minecraft:yellow_wool_stairs", -1155, Category::CONSTRUCTION);
        registry.add("minecraft:lime_wool_stairs", -1156, Category::CONSTRUCTION);
        registry.add("minecraft:green_wool_stairs", -1162, Category::CONSTRUCTION);
        registry.add("minecraft:cyan_wool_stairs", -1160, Category::CONSTRUCTION);
        registry.add("minecraft:light_blue_wool_stairs", -1154, Category::CONSTRUCTION);
        registry.add("minecraft:blue_wool_stairs", -1151, Category::CONSTRUCTION);
        registry.add("minecraft:purple_wool_stairs", -1161, Category::CONSTRUCTION);
        registry.add("minecraft:magenta_wool_stairs", -1153, Category::CONSTRUCTION);
        registry.add("minecraft:pink_wool_stairs", -1157, Category::CONSTRUCTION);
        registry.add("minecraft:white_concrete_stairs", -1200, Category::CONSTRUCTION);
        registry.add("minecraft:light_gray_concrete_stairs", -1209, Category::CONSTRUCTION);
        registry.add("minecraft:gray_concrete_stairs", -1208, Category::CONSTRUCTION);
        registry.add("minecraft:black_concrete_stairs", -1214, Category::CONSTRUCTION);
        registry.add("minecraft:brown_concrete_stairs", -1213, Category::CONSTRUCTION);
        registry.add("minecraft:red_concrete_stairs", -1199, Category::CONSTRUCTION);
        registry.add("minecraft:orange_concrete_stairs", -1202, Category::CONSTRUCTION);
        registry.add("minecraft:yellow_concrete_stairs", -1205, Category::CONSTRUCTION);
        registry.add("minecraft:lime_concrete_stairs", -1206, Category::CONSTRUCTION);
        registry.add("minecraft:green_concrete_stairs", -1212, Category::CONSTRUCTION);
        registry.add("minecraft:cyan_concrete_stairs", -1210, Category::CONSTRUCTION);
        registry.add("minecraft:light_blue_concrete_stairs", -1204, Category::CONSTRUCTION);
        registry.add("minecraft:blue_concrete_stairs", -1201, Category::CONSTRUCTION);
        registry.add("minecraft:purple_concrete_stairs", -1211, Category::CONSTRUCTION);
        registry.add("minecraft:magenta_concrete_stairs", -1203, Category::CONSTRUCTION);
        registry.add("minecraft:pink_concrete_stairs", -1207, Category::CONSTRUCTION);
        registry.add("minecraft:mossy_stone_brick_stairs", -175, Category::CONSTRUCTION);
        registry.add("minecraft:smooth_sandstone_stairs", -177, Category::CONSTRUCTION);
        registry.add("minecraft:red_sandstone_stairs", 180, Category::CONSTRUCTION);
        registry.add("minecraft:smooth_red_sandstone_stairs", -176, Category::CONSTRUCTION);
        registry.add("minecraft:granite_stairs", -169, Category::CONSTRUCTION);
        registry.add("minecraft:polished_granite_stairs", -172, Category::CONSTRUCTION);
        registry.add("minecraft:diorite_stairs", -170, Category::CONSTRUCTION);
        registry.add("minecraft:polished_diorite_stairs", -173, Category::CONSTRUCTION);
        registry.add("minecraft:andesite_stairs", -171, Category::CONSTRUCTION);
        registry.add("minecraft:polished_andesite_stairs", -174, Category::CONSTRUCTION);
        registry.add("minecraft:nether_brick_stairs", 114, Category::CONSTRUCTION);
        registry.add("minecraft:red_nether_brick_stairs", -184, Category::CONSTRUCTION);
        registry.add("minecraft:quartz_stairs", 156, Category::CONSTRUCTION);
        registry.add("minecraft:smooth_quartz_stairs", -185, Category::CONSTRUCTION);
        registry.add("minecraft:purpur_stairs", 203, Category::CONSTRUCTION);
        registry.add("minecraft:prismarine_stairs", -2, Category::CONSTRUCTION);
        registry.add("minecraft:dark_prismarine_stairs", -3, Category::CONSTRUCTION);
        registry.add("minecraft:blackstone_stairs", -276, Category::CONSTRUCTION);
        registry.add("minecraft:polished_blackstone_stairs", -292, Category::CONSTRUCTION);
        registry.add("minecraft:polished_blackstone_brick_stairs", -275, Category::CONSTRUCTION);
        registry.add("minecraft:polished_deepslate_stairs", -385, Category::CONSTRUCTION);
        registry.add("minecraft:deepslate_tile_stairs", -389, Category::CONSTRUCTION);
        registry.add("minecraft:deepslate_brick_stairs", -393, Category::CONSTRUCTION);
        registry.add("minecraft:tuff_stairs", -746, Category::CONSTRUCTION);
        registry.add("minecraft:polished_tuff_stairs", -751, Category::CONSTRUCTION);
        registry.add("minecraft:tuff_brick_stairs", -757, Category::CONSTRUCTION);
        registry.add("minecraft:cinnabar_stairs", -1112, Category::CONSTRUCTION);
        registry.add("minecraft:polished_cinnabar_stairs", -1117, Category::CONSTRUCTION);
        registry.add("minecraft:cinnabar_brick_stairs", -1122, Category::CONSTRUCTION);
        registry.add("minecraft:sulfur_stairs", -1095, Category::CONSTRUCTION);
        registry.add("minecraft:polished_sulfur_stairs", -1100, Category::CONSTRUCTION);
        registry.add("minecraft:sulfur_brick_stairs", -1105, Category::CONSTRUCTION);
        registry.add("minecraft:calcite_stairs", -1266, Category::CONSTRUCTION);
        registry.add("minecraft:polished_calcite_stairs", -1271, Category::CONSTRUCTION);
        registry.add("minecraft:polished_calcite_brick_stairs", -1276, Category::CONSTRUCTION);
        registry.add("minecraft:mud_brick_stairs", -480, Category::CONSTRUCTION);
        registry.add("minecraft:packed_ice_brick_stairs", -1257, Category::CONSTRUCTION);
        registry.add("minecraft:snow_brick_stairs", -1262, Category::CONSTRUCTION);
        registry.add("minecraft:resin_brick_stairs", -1016, Category::CONSTRUCTION);
        registry.add("minecraft:cut_copper_stairs", -354, Category::CONSTRUCTION);
        registry.add("minecraft:exposed_cut_copper_stairs", -355, Category::CONSTRUCTION);
        registry.add("minecraft:weathered_cut_copper_stairs", -356, Category::CONSTRUCTION);
        registry.add("minecraft:oxidized_cut_copper_stairs", -357, Category::CONSTRUCTION);
        registry.add("minecraft:waxed_cut_copper_stairs", -358, Category::CONSTRUCTION);
        registry.add("minecraft:waxed_exposed_cut_copper_stairs", -359, Category::CONSTRUCTION);
        registry.add("minecraft:waxed_weathered_cut_copper_stairs", -360, Category::CONSTRUCTION);
        registry.add("minecraft:waxed_oxidized_cut_copper_stairs", -448, Category::CONSTRUCTION);
        registry.add("minecraft:end_brick_stairs", -178, Category::CONSTRUCTION);
        registry.add("minecraft:prismarine_bricks_stairs", -4, Category::CONSTRUCTION);


        registry.add("minecraft:bucket", 363, Category::ITEMS, MaxStack{16}, Bucket{});
        registry.add("minecraft:water_bucket", 365, Category::ITEMS, MaxStack{1}, Bucket{"minecraft:water"});
        registry.add("minecraft:milk_bucket", 364, Category::ITEMS, MaxStack{1}, Bucket{});
        registry.add("minecraft:bread", 261, Category::EQUIPMENT, Food{.nutrition = 5, .saturation = 0.6f});
        registry.add("minecraft:stone", 1, Category::NATURE);
        registry.add("minecraft:cobblestone", 4, Category::CONSTRUCTION);
        registry.add("minecraft:dirt", 3, Category::NATURE);
        registry.add("minecraft:grass_block", 2, Category::NATURE);
        registry.add("minecraft:sand", 12, Category::NATURE);
        registry.add("minecraft:oak_log", 17, Category::NATURE);
        registry.add("minecraft:oak_planks", 5, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:glass", 20, Category::CONSTRUCTION);
        registry.add("minecraft:bedrock", 7, Category::NATURE);
        registry.add("minecraft:stone_bricks", 98, Category::CONSTRUCTION);
        registry.add("minecraft:brick_block", 45, Category::CONSTRUCTION);
        registry.add("minecraft:smooth_stone", -183, Category::CONSTRUCTION);
        registry.add("minecraft:mossy_cobblestone", 48, Category::CONSTRUCTION);
        registry.add("minecraft:birch_planks", -740, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:spruce_planks", -739, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:jungle_planks", -741, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:acacia_planks", -742, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:dark_oak_planks", -743, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:bookshelf", 47, Category::ITEMS, Burns{300});
        registry.add("minecraft:white_wool", 35, Category::CONSTRUCTION);
        registry.add("minecraft:red_wool", -556, Category::CONSTRUCTION);
        registry.add("minecraft:blue_wool", -563, Category::CONSTRUCTION);
        registry.add("minecraft:gold_block", 41, Category::CONSTRUCTION);
        registry.add("minecraft:iron_block", 42, Category::CONSTRUCTION);
        registry.add("minecraft:diamond_block", 57, Category::CONSTRUCTION);
        registry.add("minecraft:glowstone", 89, Category::ITEMS);
        registry.add("minecraft:sea_lantern", 169, Category::ITEMS);
        registry.add("minecraft:gravel", 13, Category::NATURE);
        registry.add("minecraft:clay", 82, Category::NATURE);
        registry.add("minecraft:snow", 80, Category::NATURE);
        registry.add("minecraft:obsidian", 49, Category::NATURE);
        registry.add("minecraft:netherrack", 87, Category::NATURE);
        registry.add("minecraft:crafting_table", 58, Category::ITEMS, Burns{300});

        registry.add("minecraft:ender_chest", 130, Category::ITEMS);
        registry.add("minecraft:ender_eye", 437, Category::ITEMS);
        registry.add("minecraft:cobblestone_wall", 139, Category::CONSTRUCTION);
        registry.add("minecraft:mossy_cobblestone_wall", -971, Category::CONSTRUCTION);
        registry.add("minecraft:granite_wall", -972, Category::CONSTRUCTION);
        registry.add("minecraft:diorite_wall", -973, Category::CONSTRUCTION);
        registry.add("minecraft:andesite_wall", -974, Category::CONSTRUCTION);
        registry.add("minecraft:sandstone_wall", -975, Category::CONSTRUCTION);
        registry.add("minecraft:red_sandstone_wall", -982, Category::CONSTRUCTION);
        registry.add("minecraft:stone_brick_wall", -977, Category::CONSTRUCTION);
        registry.add("minecraft:mossy_stone_brick_wall", -978, Category::CONSTRUCTION);
        registry.add("minecraft:brick_wall", -976, Category::CONSTRUCTION);
        registry.add("minecraft:nether_brick_wall", -979, Category::CONSTRUCTION);
        registry.add("minecraft:red_nether_brick_wall", -983, Category::CONSTRUCTION);
        registry.add("minecraft:end_stone_brick_wall", -980, Category::CONSTRUCTION);
        registry.add("minecraft:prismarine_wall", -981, Category::CONSTRUCTION);
        registry.add("minecraft:blackstone_wall", -277, Category::CONSTRUCTION);
        registry.add("minecraft:polished_blackstone_wall", -297, Category::CONSTRUCTION);
        registry.add("minecraft:polished_blackstone_brick_wall", -278, Category::CONSTRUCTION);
        registry.add("minecraft:cobbled_deepslate_wall", -382, Category::CONSTRUCTION);
        registry.add("minecraft:deepslate_tile_wall", -390, Category::CONSTRUCTION);
        registry.add("minecraft:polished_deepslate_wall", -386, Category::CONSTRUCTION);
        registry.add("minecraft:deepslate_brick_wall", -394, Category::CONSTRUCTION);
        registry.add("minecraft:tuff_wall", -747, Category::CONSTRUCTION);
        registry.add("minecraft:tuff_brick_wall", -758, Category::CONSTRUCTION);
        registry.add("minecraft:polished_tuff_wall", -752, Category::CONSTRUCTION);
        registry.add("minecraft:cinnabar_wall", -1113, Category::CONSTRUCTION);
        registry.add("minecraft:polished_cinnabar_wall", -1118, Category::CONSTRUCTION);
        registry.add("minecraft:cinnabar_brick_wall", -1123, Category::CONSTRUCTION);
        registry.add("minecraft:sulfur_wall", -1096, Category::CONSTRUCTION);
        registry.add("minecraft:polished_sulfur_wall", -1101, Category::CONSTRUCTION);
        registry.add("minecraft:sulfur_brick_wall", -1106, Category::CONSTRUCTION);
        registry.add("minecraft:calcite_wall", -1269, Category::CONSTRUCTION);
        registry.add("minecraft:polished_calcite_wall", -1274, Category::CONSTRUCTION);
        registry.add("minecraft:polished_calcite_brick_wall", -1279, Category::CONSTRUCTION);
        registry.add("minecraft:mud_brick_wall", -481, Category::CONSTRUCTION);
        registry.add("minecraft:packed_ice_brick_wall", -1259, Category::CONSTRUCTION);
        registry.add("minecraft:snow_brick_wall", -1265, Category::CONSTRUCTION);
        registry.add("minecraft:resin_brick_wall", -1017, Category::CONSTRUCTION);
        registry.add("minecraft:oak_fence", 85, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:spruce_fence", -579, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:birch_fence", -576, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:jungle_fence", -578, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:acacia_fence", -575, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:dark_oak_fence", -577, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:mangrove_fence", -491, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:poplar_fence", -1128, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:cherry_fence", -532, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:pale_oak_fence", -991, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:bamboo_fence", -515, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:crimson_fence", -256, Category::CONSTRUCTION);
        registry.add("minecraft:warped_fence", -257, Category::CONSTRUCTION);
        registry.add("minecraft:fence_gate", 107, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:spruce_fence_gate", 183, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:birch_fence_gate", 184, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:jungle_fence_gate", 185, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:acacia_fence_gate", 187, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:dark_oak_fence_gate", 186, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:mangrove_fence_gate", -492, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:poplar_fence_gate", -1129, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:cherry_fence_gate", -533, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:pale_oak_fence_gate", -992, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:bamboo_fence_gate", -516, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:crimson_fence_gate", -258, Category::CONSTRUCTION);
        registry.add("minecraft:warped_fence_gate", -259, Category::CONSTRUCTION);
        registry.add("minecraft:wooden_door", 362, Category::CONSTRUCTION, Burns{200});
        registry.add("minecraft:spruce_door", 563, Category::CONSTRUCTION, Burns{200});
        registry.add("minecraft:birch_door", 564, Category::CONSTRUCTION, Burns{200});
        registry.add("minecraft:jungle_door", 565, Category::CONSTRUCTION, Burns{200});
        registry.add("minecraft:acacia_door", 566, Category::CONSTRUCTION, Burns{200});
        registry.add("minecraft:dark_oak_door", 567, Category::CONSTRUCTION, Burns{200});
        registry.add("minecraft:mangrove_door", 648, Category::CONSTRUCTION, Burns{200});
        registry.add("minecraft:poplar_door", -1127, Category::CONSTRUCTION, Burns{200});
        registry.add("minecraft:cherry_door", -531, Category::CONSTRUCTION, Burns{200});
        registry.add("minecraft:pale_oak_door", -990, Category::CONSTRUCTION, Burns{200});
        registry.add("minecraft:bamboo_door", -517, Category::CONSTRUCTION, Burns{200});
        registry.add("minecraft:iron_door", 375, Category::CONSTRUCTION);
        registry.add("minecraft:crimson_door", 632, Category::CONSTRUCTION);
        registry.add("minecraft:warped_door", 633, Category::CONSTRUCTION);
        registry.add("minecraft:copper_door", -784, Category::CONSTRUCTION);
        registry.add("minecraft:exposed_copper_door", -785, Category::CONSTRUCTION);
        registry.add("minecraft:weathered_copper_door", -786, Category::CONSTRUCTION);
        registry.add("minecraft:oxidized_copper_door", -787, Category::CONSTRUCTION);
        registry.add("minecraft:waxed_copper_door", -788, Category::CONSTRUCTION);
        registry.add("minecraft:waxed_exposed_copper_door", -789, Category::CONSTRUCTION);
        registry.add("minecraft:waxed_weathered_copper_door", -790, Category::CONSTRUCTION);
        registry.add("minecraft:waxed_oxidized_copper_door", -791, Category::CONSTRUCTION);

        registry.add("minecraft:trapdoor", 96, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:spruce_trapdoor", -149, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:birch_trapdoor", -146, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:jungle_trapdoor", -148, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:acacia_trapdoor", -145, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:dark_oak_trapdoor", -147, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:mangrove_trapdoor", -496, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:poplar_trapdoor", -1139, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:cherry_trapdoor", -543, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:pale_oak_trapdoor", -1002, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:bamboo_trapdoor", -520, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:iron_trapdoor", 167, Category::CONSTRUCTION);
        registry.add("minecraft:crimson_trapdoor", -246, Category::CONSTRUCTION);
        registry.add("minecraft:warped_trapdoor", -247, Category::CONSTRUCTION);
        registry.add("minecraft:copper_trapdoor", -792, Category::CONSTRUCTION);
        registry.add("minecraft:exposed_copper_trapdoor", -793, Category::CONSTRUCTION);
        registry.add("minecraft:weathered_copper_trapdoor", -794, Category::CONSTRUCTION);
        registry.add("minecraft:oxidized_copper_trapdoor", -795, Category::CONSTRUCTION);
        registry.add("minecraft:waxed_copper_trapdoor", -796, Category::CONSTRUCTION);
        registry.add("minecraft:waxed_exposed_copper_trapdoor", -797, Category::CONSTRUCTION);
        registry.add("minecraft:waxed_weathered_copper_trapdoor", -798, Category::CONSTRUCTION);
        registry.add("minecraft:waxed_oxidized_copper_trapdoor", -799, Category::CONSTRUCTION);

        registry.add("minecraft:stripped_oak_log", -10, Category::NATURE);
        registry.add("minecraft:spruce_log", -569, Category::NATURE);
        registry.add("minecraft:stripped_spruce_log", -5, Category::NATURE);
        registry.add("minecraft:birch_log", -570, Category::NATURE);
        registry.add("minecraft:stripped_birch_log", -6, Category::NATURE);
        registry.add("minecraft:jungle_log", -571, Category::NATURE);
        registry.add("minecraft:stripped_jungle_log", -7, Category::NATURE);
        registry.add("minecraft:acacia_log", 162, Category::NATURE);
        registry.add("minecraft:stripped_acacia_log", -8, Category::NATURE);
        registry.add("minecraft:dark_oak_log", -572, Category::NATURE);
        registry.add("minecraft:stripped_dark_oak_log", -9, Category::NATURE);
        registry.add("minecraft:mangrove_log", -484, Category::NATURE);
        registry.add("minecraft:stripped_mangrove_log", -485, Category::NATURE);
        registry.add("minecraft:poplar_log", -1132, Category::NATURE);
        registry.add("minecraft:stripped_poplar_log", -1131, Category::NATURE);
        registry.add("minecraft:cherry_log", -536, Category::NATURE);
        registry.add("minecraft:stripped_cherry_log", -535, Category::NATURE);
        registry.add("minecraft:pale_oak_log", -995, Category::NATURE);
        registry.add("minecraft:stripped_pale_oak_log", -994, Category::NATURE);
        registry.add("minecraft:crimson_stem", -225, Category::NATURE);
        registry.add("minecraft:stripped_crimson_stem", -240, Category::NATURE);
        registry.add("minecraft:warped_stem", -226, Category::NATURE);
        registry.add("minecraft:stripped_warped_stem", -241, Category::NATURE);
        registry.add("minecraft:oak_wood", -212, Category::NATURE);
        registry.add("minecraft:stripped_oak_wood", -819, Category::NATURE);
        registry.add("minecraft:spruce_wood", -814, Category::NATURE);
        registry.add("minecraft:stripped_spruce_wood", -820, Category::NATURE);
        registry.add("minecraft:birch_wood", -815, Category::NATURE);
        registry.add("minecraft:stripped_birch_wood", -821, Category::NATURE);
        registry.add("minecraft:jungle_wood", -816, Category::NATURE);
        registry.add("minecraft:stripped_jungle_wood", -822, Category::NATURE);
        registry.add("minecraft:acacia_wood", -817, Category::NATURE);
        registry.add("minecraft:stripped_acacia_wood", -823, Category::NATURE);
        registry.add("minecraft:dark_oak_wood", -818, Category::NATURE);
        registry.add("minecraft:stripped_dark_oak_wood", -824, Category::NATURE);
        registry.add("minecraft:mangrove_wood", -497, Category::NATURE);
        registry.add("minecraft:stripped_mangrove_wood", -498, Category::NATURE);
        registry.add("minecraft:poplar_wood", -1142, Category::NATURE);
        registry.add("minecraft:stripped_poplar_wood", -1141, Category::NATURE);
        registry.add("minecraft:cherry_wood", -546, Category::NATURE);
        registry.add("minecraft:stripped_cherry_wood", -545, Category::NATURE);
        registry.add("minecraft:pale_oak_wood", -1005, Category::NATURE);
        registry.add("minecraft:stripped_pale_oak_wood", -1004, Category::NATURE);
        registry.add("minecraft:crimson_hyphae", -299, Category::NATURE);
        registry.add("minecraft:stripped_crimson_hyphae", -300, Category::NATURE);
        registry.add("minecraft:warped_hyphae", -298, Category::NATURE);
        registry.add("minecraft:stripped_warped_hyphae", -301, Category::NATURE);
        registry.add("minecraft:bamboo_block", -527, Category::NATURE);
        registry.add("minecraft:stripped_bamboo_block", -528, Category::NATURE);
        registry.add("minecraft:oak_leaves", 18, Category::NATURE);
        registry.add("minecraft:spruce_leaves", -800, Category::NATURE);
        registry.add("minecraft:birch_leaves", -801, Category::NATURE);
        registry.add("minecraft:jungle_leaves", -802, Category::NATURE);
        registry.add("minecraft:acacia_leaves", 161, Category::NATURE);
        registry.add("minecraft:dark_oak_leaves", -803, Category::NATURE);
        registry.add("minecraft:mangrove_leaves", -472, Category::NATURE);
        registry.add("minecraft:red_poplar_leaves", -1145, Category::NATURE);
        registry.add("minecraft:orange_poplar_leaves", -1144, Category::NATURE);
        registry.add("minecraft:yellow_poplar_leaves", -1146, Category::NATURE);
        registry.add("minecraft:cherry_leaves", -548, Category::NATURE);
        registry.add("minecraft:pale_oak_leaves", -1007, Category::NATURE);
        registry.add("minecraft:azalea_leaves", -324, Category::NATURE);
        registry.add("minecraft:azalea_leaves_flowered", -325, Category::NATURE);
        registry.add("minecraft:oak_sapling", 6, Category::NATURE, Burns{100});
        registry.add("minecraft:spruce_sapling", -825, Category::NATURE, Burns{100});
        registry.add("minecraft:birch_sapling", -826, Category::NATURE, Burns{100});
        registry.add("minecraft:jungle_sapling", -827, Category::NATURE, Burns{100});
        registry.add("minecraft:acacia_sapling", -828, Category::NATURE, Burns{100});
        registry.add("minecraft:dark_oak_sapling", -829, Category::NATURE, Burns{100});
        registry.add("minecraft:poplar_sapling", -1143, Category::NATURE, Burns{100});
        registry.add("minecraft:cherry_sapling", -547, Category::NATURE, Burns{100});
        registry.add("minecraft:pale_oak_sapling", -1006, Category::NATURE, Burns{100});
        registry.add("minecraft:mangrove_propagule", -474, Category::NATURE, Burns{100});
        registry.add("minecraft:azalea", -337, Category::NATURE, Burns{100});
        registry.add("minecraft:flowering_azalea", -338, Category::NATURE, Burns{100});
        registry.add("minecraft:crimson_fungus", -228, Category::NATURE);
        registry.add("minecraft:warped_fungus", -229, Category::NATURE);
        registry.add("minecraft:mangrove_roots", -482, Category::NATURE, Burns{300});
        registry.add("minecraft:muddy_mangrove_roots", -483, Category::NATURE);
        registry.add("minecraft:nether_wart_block", 214, Category::NATURE);
        registry.add("minecraft:warped_wart_block", -227, Category::NATURE);
        registry.add("minecraft:chest", 54, Category::ITEMS, Burns{300});
        registry.add("minecraft:furnace", 61, Category::ITEMS);
        registry.add("minecraft:bed", 421, Category::ITEMS, MaxStack{1});
        registry.add("minecraft:coal", 304, Category::ITEMS, Burns{1600});
        registry.add("minecraft:charcoal", 305, Category::ITEMS, Burns{1600});
        registry.add("minecraft:raw_iron", 516, Category::ITEMS);
        registry.add("minecraft:iron_ingot", 307, Category::ITEMS);
        registry.add("minecraft:raw_copper", 518, Category::ITEMS);
        registry.add("minecraft:copper_ingot", 515, Category::ITEMS);
        registry.add("minecraft:clay_ball", 387, Category::ITEMS);
        registry.add("minecraft:brick", 386, Category::ITEMS);
        registry.add("minecraft:netherbrick", 533, Category::ITEMS);
        registry.add("minecraft:coal_ore", 16, Category::NATURE);
        registry.add("minecraft:iron_ore", 15, Category::NATURE);
        registry.add("minecraft:gold_ore", 14, Category::NATURE);
        registry.add("minecraft:diamond_ore", 56, Category::NATURE);
        registry.add("minecraft:deepslate_coal_ore", -406, Category::NATURE);
        registry.add("minecraft:deepslate_iron_ore", -401, Category::NATURE);
        registry.add("minecraft:deepslate_gold_ore", -402, Category::NATURE);
        registry.add("minecraft:deepslate_diamond_ore", -405, Category::NATURE);
        registry.add("minecraft:deepslate", -378, Category::NATURE);
        registry.add("minecraft:cobbled_deepslate", -379, Category::CONSTRUCTION);
        registry.add("minecraft:sandstone", 24, Category::CONSTRUCTION);
        registry.add("minecraft:hardened_clay", 172, Category::CONSTRUCTION);
        registry.add("minecraft:red_sand", -949, Category::NATURE);
        registry.add("minecraft:coarse_dirt", -962, Category::NATURE);
        registry.add("minecraft:podzol", 243, Category::NATURE);
        registry.add("minecraft:mycelium", 110, Category::NATURE);
        registry.add("minecraft:raw_gold", 517, Category::ITEMS);
        registry.add("minecraft:gold_ingot", 308, Category::ITEMS);
        registry.add("minecraft:diamond", 306, Category::ITEMS);
        registry.add("minecraft:wheat_seeds", 291, Category::NATURE, Plants{"minecraft:wheat"});
        registry.add("minecraft:wheat", 337, Category::NATURE);
        registry.add("minecraft:iron_sword", 309, Category::EQUIPMENT, MaxStack{1}, Weapon{7}, Durability{250});
        registry.add("minecraft:rotten_flesh", 277, Category::NATURE, Food{.nutrition = 4, .saturation = 0.1f});
        registry.add("minecraft:carrot", 279, Category::NATURE, Food{.nutrition = 3, .saturation = 0.6f});
        registry.add("minecraft:potato", 280, Category::NATURE, Food{.nutrition = 1, .saturation = 0.3f});
        registry.add("minecraft:mutton", 560, Category::NATURE, Food{.nutrition = 2, .saturation = 0.3f});
        registry.add("minecraft:cooked_mutton", 561, Category::EQUIPMENT, Food{.nutrition = 6, .saturation = 0.8f});
        registry.add("minecraft:iron_pickaxe", 299, Category::EQUIPMENT, MaxStack{1},
                     Tool{ToolKind::PICKAXE, ToolTier::IRON, 6.f}, Durability{250});

        registry.add("minecraft:flint", 359, Category::ITEMS);
        registry.add("minecraft:flint_and_steel", 301, Category::EQUIPMENT, MaxStack{1}, Durability{64}, Ignites{});
        registry.add("minecraft:bow", 302, Category::EQUIPMENT, MaxStack{1});
        registry.add("minecraft:elytra", 574, Category::EQUIPMENT, MaxStack{1});
        registry.add("minecraft:stick", 323, Category::ITEMS, Burns{100});
        registry.add("minecraft:torch", 50, Category::ITEMS);
        registry.add("minecraft:soul_torch", -268, Category::ITEMS);
        registry.add("minecraft:copper_torch", -1082, Category::ITEMS);
        registry.add("minecraft:iron_axe", 300, Category::EQUIPMENT, MaxStack{1},
                     Tool{ToolKind::AXE, ToolTier::IRON, 6.f}, Durability{250});
        registry.add("minecraft:iron_shovel", 298, Category::EQUIPMENT, MaxStack{1},
                     Tool{ToolKind::SHOVEL, ToolTier::IRON, 6.f}, Durability{250});
        registry.add("minecraft:iron_hoe", 334, Category::EQUIPMENT, MaxStack{1},
                     Tool{ToolKind::HOE, ToolTier::IRON, 6.f}, Durability{250});
        registry.add("minecraft:wooden_pickaxe", 312, Category::EQUIPMENT, MaxStack{1},
                     Tool{ToolKind::PICKAXE, ToolTier::WOOD, 2.f}, Durability{59}, Burns{200});
        registry.add("minecraft:wooden_axe", 313, Category::EQUIPMENT, MaxStack{1},
                     Tool{ToolKind::AXE, ToolTier::WOOD, 2.f}, Durability{59}, Burns{200});
        registry.add("minecraft:wooden_shovel", 311, Category::EQUIPMENT, MaxStack{1},
                     Tool{ToolKind::SHOVEL, ToolTier::WOOD, 2.f}, Durability{59}, Burns{200});
        registry.add("minecraft:wooden_hoe", 332, Category::EQUIPMENT, MaxStack{1},
                     Tool{ToolKind::HOE, ToolTier::WOOD, 2.f}, Durability{59}, Burns{200});
        registry.add("minecraft:stone_pickaxe", 316, Category::EQUIPMENT, MaxStack{1},
                     Tool{ToolKind::PICKAXE, ToolTier::STONE, 4.f}, Durability{131});
        registry.add("minecraft:stone_axe", 317, Category::EQUIPMENT, MaxStack{1},
                     Tool{ToolKind::AXE, ToolTier::STONE, 4.f}, Durability{131});
        registry.add("minecraft:stone_shovel", 315, Category::EQUIPMENT, MaxStack{1},
                     Tool{ToolKind::SHOVEL, ToolTier::STONE, 4.f}, Durability{131});
        registry.add("minecraft:stone_hoe", 333, Category::EQUIPMENT, MaxStack{1},
                     Tool{ToolKind::HOE, ToolTier::STONE, 4.f}, Durability{131});
        registry.add("minecraft:copper_pickaxe", 751, Category::EQUIPMENT, MaxStack{1},
                     Tool{ToolKind::PICKAXE, ToolTier::STONE, 5.f}, Durability{190});
        registry.add("minecraft:copper_axe", 752, Category::EQUIPMENT, MaxStack{1},
                     Tool{ToolKind::AXE, ToolTier::STONE, 5.f}, Durability{190});
        registry.add("minecraft:copper_shovel", 750, Category::EQUIPMENT, MaxStack{1},
                     Tool{ToolKind::SHOVEL, ToolTier::STONE, 5.f}, Durability{190});
        registry.add("minecraft:copper_hoe", 753, Category::EQUIPMENT, MaxStack{1},
                     Tool{ToolKind::HOE, ToolTier::STONE, 5.f}, Durability{190});
        registry.add("minecraft:golden_pickaxe", 327, Category::EQUIPMENT, MaxStack{1},
                     Tool{ToolKind::PICKAXE, ToolTier::WOOD, 12.f}, Durability{32});
        registry.add("minecraft:golden_axe", 328, Category::EQUIPMENT, MaxStack{1},
                     Tool{ToolKind::AXE, ToolTier::WOOD, 12.f}, Durability{32});
        registry.add("minecraft:golden_shovel", 326, Category::EQUIPMENT, MaxStack{1},
                     Tool{ToolKind::SHOVEL, ToolTier::WOOD, 12.f}, Durability{32});
        registry.add("minecraft:golden_hoe", 336, Category::EQUIPMENT, MaxStack{1},
                     Tool{ToolKind::HOE, ToolTier::WOOD, 12.f}, Durability{32});
        registry.add("minecraft:diamond_pickaxe", 320, Category::EQUIPMENT, MaxStack{1},
                     Tool{ToolKind::PICKAXE, ToolTier::DIAMOND, 8.f}, Durability{1561});
        registry.add("minecraft:diamond_axe", 321, Category::EQUIPMENT, MaxStack{1},
                     Tool{ToolKind::AXE, ToolTier::DIAMOND, 8.f}, Durability{1561});
        registry.add("minecraft:diamond_shovel", 319, Category::EQUIPMENT, MaxStack{1},
                     Tool{ToolKind::SHOVEL, ToolTier::DIAMOND, 8.f}, Durability{1561});
        registry.add("minecraft:diamond_hoe", 335, Category::EQUIPMENT, MaxStack{1},
                     Tool{ToolKind::HOE, ToolTier::DIAMOND, 8.f}, Durability{1561});
        registry.add("minecraft:netherite_pickaxe", 621, Category::EQUIPMENT, MaxStack{1},
                     Tool{ToolKind::PICKAXE, ToolTier::DIAMOND, 9.f}, Durability{2031}, Weapon{7});
        registry.add("minecraft:netherite_axe", 622, Category::EQUIPMENT, MaxStack{1},
                     Tool{ToolKind::AXE, ToolTier::DIAMOND, 9.f}, Durability{2031}, Weapon{8});
        registry.add("minecraft:netherite_shovel", 620, Category::EQUIPMENT, MaxStack{1},
                     Tool{ToolKind::SHOVEL, ToolTier::DIAMOND, 9.f}, Durability{2031}, Weapon{6});
        registry.add("minecraft:netherite_hoe", 623, Category::EQUIPMENT, MaxStack{1},
                     Tool{ToolKind::HOE, ToolTier::DIAMOND, 9.f}, Durability{2031}, Weapon{7});
        registry.add("minecraft:grass_path", 198, Category::NATURE);
        registry.add("minecraft:paper", 389, Category::ITEMS);
        registry.add("minecraft:leather", 384, Category::ITEMS);
        registry.add("minecraft:frame", 524, Category::ITEMS);
        registry.add("minecraft:empty_map", 526, Category::EQUIPMENT);
        // намальована мапа; по одній у слоті, бо всі вони різні
        registry.add("minecraft:filled_map", 423, Category::EQUIPMENT, MaxStack{1}, Hidden{});

        // матеріали та їхні полублоки
        registry.add("minecraft:mangrove_planks", -486, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:mangrove_slab", -489, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:poplar_planks", -1133, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:poplar_slab", -1135, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:cherry_planks", -537, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:cherry_slab", -539, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:pale_oak_planks", -996, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:pale_oak_slab", -998, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:bamboo_planks", -510, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:bamboo_slab", -513, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:bamboo_mosaic", -509, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:bamboo_mosaic_slab", -524, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:mossy_stone_bricks", -868, Category::CONSTRUCTION);
        registry.add("minecraft:mossy_stone_brick_slab", -166, Category::CONSTRUCTION);
        registry.add("minecraft:cut_sandstone", -945, Category::CONSTRUCTION);
        registry.add("minecraft:cut_sandstone_slab", -900, Category::CONSTRUCTION);
        registry.add("minecraft:smooth_sandstone", -946, Category::CONSTRUCTION);
        registry.add("minecraft:smooth_sandstone_slab", -889, Category::CONSTRUCTION);
        registry.add("minecraft:red_sandstone", 179, Category::CONSTRUCTION);
        registry.add("minecraft:red_sandstone_slab", 182, Category::CONSTRUCTION);
        registry.add("minecraft:cut_red_sandstone", -957, Category::CONSTRUCTION);
        registry.add("minecraft:cut_red_sandstone_slab", -901, Category::CONSTRUCTION);
        registry.add("minecraft:smooth_red_sandstone", -958, Category::CONSTRUCTION);
        registry.add("minecraft:smooth_red_sandstone_slab", -891, Category::CONSTRUCTION);
        registry.add("minecraft:granite", -590, Category::NATURE);
        registry.add("minecraft:granite_slab", -896, Category::CONSTRUCTION);
        registry.add("minecraft:polished_granite", -591, Category::NATURE);
        registry.add("minecraft:polished_granite_slab", -897, Category::CONSTRUCTION);
        registry.add("minecraft:diorite", -592, Category::NATURE);
        registry.add("minecraft:diorite_slab", -894, Category::CONSTRUCTION);
        registry.add("minecraft:polished_diorite", -593, Category::NATURE);
        registry.add("minecraft:polished_diorite_slab", -895, Category::CONSTRUCTION);
        registry.add("minecraft:andesite", -594, Category::NATURE);
        registry.add("minecraft:andesite_slab", -893, Category::CONSTRUCTION);
        registry.add("minecraft:polished_andesite", -595, Category::NATURE);
        registry.add("minecraft:polished_andesite_slab", -892, Category::CONSTRUCTION);
        registry.add("minecraft:nether_brick", 112, Category::CONSTRUCTION);
        registry.add("minecraft:nether_brick_slab", -877, Category::CONSTRUCTION);
        registry.add("minecraft:red_nether_brick", 215, Category::CONSTRUCTION);
        registry.add("minecraft:red_nether_brick_slab", -890, Category::CONSTRUCTION);
        registry.add("minecraft:end_bricks", 206, Category::CONSTRUCTION);
        registry.add("minecraft:end_stone_brick_slab", -162, Category::CONSTRUCTION);
        registry.add("minecraft:quartz_block", 155, Category::CONSTRUCTION);
        registry.add("minecraft:quartz_slab", -876, Category::CONSTRUCTION);
        registry.add("minecraft:smooth_quartz", -955, Category::CONSTRUCTION);
        registry.add("minecraft:smooth_quartz_slab", -898, Category::CONSTRUCTION);
        registry.add("minecraft:purpur_block", 201, Category::CONSTRUCTION);
        registry.add("minecraft:purpur_slab", -884, Category::CONSTRUCTION);
        registry.add("minecraft:prismarine", 168, Category::CONSTRUCTION);
        registry.add("minecraft:prismarine_slab", -885, Category::CONSTRUCTION);
        registry.add("minecraft:dark_prismarine", -947, Category::CONSTRUCTION);
        registry.add("minecraft:dark_prismarine_slab", -886, Category::CONSTRUCTION);
        registry.add("minecraft:prismarine_bricks", -948, Category::CONSTRUCTION);
        registry.add("minecraft:prismarine_brick_slab", -887, Category::CONSTRUCTION);
        registry.add("minecraft:crimson_planks", -242, Category::CONSTRUCTION);
        registry.add("minecraft:crimson_slab", -264, Category::CONSTRUCTION);
        registry.add("minecraft:warped_planks", -243, Category::CONSTRUCTION);
        registry.add("minecraft:warped_slab", -265, Category::CONSTRUCTION);
        registry.add("minecraft:blackstone", -273, Category::NATURE);
        registry.add("minecraft:blackstone_slab", -282, Category::CONSTRUCTION);
        registry.add("minecraft:polished_blackstone", -291, Category::NATURE);
        registry.add("minecraft:polished_blackstone_slab", -293, Category::CONSTRUCTION);
        registry.add("minecraft:polished_blackstone_bricks", -274, Category::CONSTRUCTION);
        registry.add("minecraft:polished_blackstone_brick_slab", -284, Category::CONSTRUCTION);
        registry.add("minecraft:polished_deepslate", -383, Category::NATURE);
        registry.add("minecraft:polished_deepslate_slab", -384, Category::CONSTRUCTION);
        registry.add("minecraft:deepslate_tiles", -387, Category::CONSTRUCTION);
        registry.add("minecraft:deepslate_tile_slab", -388, Category::CONSTRUCTION);
        registry.add("minecraft:deepslate_bricks", -391, Category::CONSTRUCTION);
        registry.add("minecraft:deepslate_brick_slab", -392, Category::CONSTRUCTION);
        registry.add("minecraft:tuff", -333, Category::NATURE);
        registry.add("minecraft:tuff_slab", -744, Category::CONSTRUCTION);
        registry.add("minecraft:polished_tuff", -748, Category::NATURE);
        registry.add("minecraft:polished_tuff_slab", -749, Category::CONSTRUCTION);
        registry.add("minecraft:tuff_bricks", -754, Category::CONSTRUCTION);
        registry.add("minecraft:tuff_brick_slab", -755, Category::CONSTRUCTION);
        registry.add("minecraft:cinnabar", -1109, Category::NATURE);
        registry.add("minecraft:cinnabar_slab", -1110, Category::CONSTRUCTION);
        registry.add("minecraft:polished_cinnabar", -1114, Category::NATURE);
        registry.add("minecraft:polished_cinnabar_slab", -1115, Category::CONSTRUCTION);
        registry.add("minecraft:cinnabar_bricks", -1119, Category::CONSTRUCTION);
        registry.add("minecraft:cinnabar_brick_slab", -1120, Category::CONSTRUCTION);
        registry.add("minecraft:sulfur", -1092, Category::NATURE);
        registry.add("minecraft:sulfur_slab", -1093, Category::CONSTRUCTION);
        registry.add("minecraft:polished_sulfur", -1097, Category::NATURE);
        registry.add("minecraft:polished_sulfur_slab", -1098, Category::CONSTRUCTION);
        registry.add("minecraft:sulfur_bricks", -1102, Category::CONSTRUCTION);
        registry.add("minecraft:sulfur_brick_slab", -1103, Category::CONSTRUCTION);
        registry.add("minecraft:calcite", -326, Category::NATURE);
        registry.add("minecraft:calcite_slab", -1267, Category::CONSTRUCTION);
        registry.add("minecraft:polished_calcite", -1275, Category::NATURE);
        registry.add("minecraft:polished_calcite_slab", -1272, Category::CONSTRUCTION);
        registry.add("minecraft:polished_calcite_bricks", -1280, Category::CONSTRUCTION);
        registry.add("minecraft:polished_calcite_brick_slab", -1277, Category::CONSTRUCTION);
        registry.add("minecraft:mud_bricks", -475, Category::CONSTRUCTION);
        registry.add("minecraft:mud_brick_slab", -478, Category::CONSTRUCTION);
        registry.add("minecraft:packed_ice_bricks", -1250, Category::CONSTRUCTION);
        registry.add("minecraft:packed_ice_brick_slab", -1256, Category::CONSTRUCTION);
        registry.add("minecraft:snow_bricks", -1261, Category::CONSTRUCTION);
        registry.add("minecraft:snow_brick_slab", -1263, Category::CONSTRUCTION);
        registry.add("minecraft:resin_bricks", -1013, Category::CONSTRUCTION);
        registry.add("minecraft:resin_brick_slab", -1014, Category::CONSTRUCTION);
        registry.add("minecraft:cut_copper", -347, Category::CONSTRUCTION);
        registry.add("minecraft:cut_copper_slab", -361, Category::CONSTRUCTION);
        registry.add("minecraft:exposed_cut_copper", -348, Category::CONSTRUCTION);
        registry.add("minecraft:exposed_cut_copper_slab", -362, Category::CONSTRUCTION);
        registry.add("minecraft:weathered_cut_copper", -349, Category::CONSTRUCTION);
        registry.add("minecraft:weathered_cut_copper_slab", -363, Category::CONSTRUCTION);
        registry.add("minecraft:oxidized_cut_copper", -350, Category::CONSTRUCTION);
        registry.add("minecraft:oxidized_cut_copper_slab", -364, Category::CONSTRUCTION);
        registry.add("minecraft:waxed_cut_copper", -351, Category::CONSTRUCTION);
        registry.add("minecraft:waxed_cut_copper_slab", -365, Category::CONSTRUCTION);
        registry.add("minecraft:waxed_exposed_cut_copper", -352, Category::CONSTRUCTION);
        registry.add("minecraft:waxed_exposed_cut_copper_slab", -366, Category::CONSTRUCTION);
        registry.add("minecraft:waxed_weathered_cut_copper", -353, Category::CONSTRUCTION);
        registry.add("minecraft:waxed_weathered_cut_copper_slab", -367, Category::CONSTRUCTION);
        registry.add("minecraft:waxed_oxidized_cut_copper", -447, Category::CONSTRUCTION);
        registry.add("minecraft:waxed_oxidized_cut_copper_slab", -449, Category::CONSTRUCTION);
        registry.add("minecraft:light_gray_wool", -552, Category::CONSTRUCTION);
        registry.add("minecraft:light_gray_wool_slab", -1166, Category::CONSTRUCTION);
        registry.add("minecraft:gray_wool", -553, Category::CONSTRUCTION);
        registry.add("minecraft:gray_wool_slab", -1167, Category::CONSTRUCTION);
        registry.add("minecraft:black_wool", -554, Category::CONSTRUCTION);
        registry.add("minecraft:black_wool_slab", -1168, Category::CONSTRUCTION);
        registry.add("minecraft:brown_wool", -555, Category::CONSTRUCTION);
        registry.add("minecraft:brown_wool_slab", -1169, Category::CONSTRUCTION);
        registry.add("minecraft:orange_wool", -557, Category::CONSTRUCTION);
        registry.add("minecraft:orange_wool_slab", -1171, Category::CONSTRUCTION);
        registry.add("minecraft:yellow_wool", -558, Category::CONSTRUCTION);
        registry.add("minecraft:yellow_wool_slab", -1172, Category::CONSTRUCTION);
        registry.add("minecraft:lime_wool", -559, Category::CONSTRUCTION);
        registry.add("minecraft:lime_wool_slab", -1173, Category::CONSTRUCTION);
        registry.add("minecraft:green_wool", -560, Category::CONSTRUCTION);
        registry.add("minecraft:green_wool_slab", -1174, Category::CONSTRUCTION);
        registry.add("minecraft:cyan_wool", -561, Category::CONSTRUCTION);
        registry.add("minecraft:cyan_wool_slab", -1175, Category::CONSTRUCTION);
        registry.add("minecraft:light_blue_wool", -562, Category::CONSTRUCTION);
        registry.add("minecraft:light_blue_wool_slab", -1176, Category::CONSTRUCTION);
        registry.add("minecraft:purple_wool", -564, Category::CONSTRUCTION);
        registry.add("minecraft:purple_wool_slab", -1178, Category::CONSTRUCTION);
        registry.add("minecraft:magenta_wool", -565, Category::CONSTRUCTION);
        registry.add("minecraft:magenta_wool_slab", -1179, Category::CONSTRUCTION);
        registry.add("minecraft:pink_wool", -566, Category::CONSTRUCTION);
        registry.add("minecraft:pink_wool_slab", -1180, Category::CONSTRUCTION);
        registry.add("minecraft:white_concrete", 236, Category::CONSTRUCTION);
        registry.add("minecraft:white_concrete_slab", -1215, Category::CONSTRUCTION);
        registry.add("minecraft:light_gray_concrete", -635, Category::CONSTRUCTION);
        registry.add("minecraft:light_gray_concrete_slab", -1216, Category::CONSTRUCTION);
        registry.add("minecraft:gray_concrete", -634, Category::CONSTRUCTION);
        registry.add("minecraft:gray_concrete_slab", -1217, Category::CONSTRUCTION);
        registry.add("minecraft:black_concrete", -642, Category::CONSTRUCTION);
        registry.add("minecraft:black_concrete_slab", -1218, Category::CONSTRUCTION);
        registry.add("minecraft:brown_concrete", -639, Category::CONSTRUCTION);
        registry.add("minecraft:brown_concrete_slab", -1219, Category::CONSTRUCTION);
        registry.add("minecraft:red_concrete", -641, Category::CONSTRUCTION);
        registry.add("minecraft:red_concrete_slab", -1220, Category::CONSTRUCTION);
        registry.add("minecraft:orange_concrete", -628, Category::CONSTRUCTION);
        registry.add("minecraft:orange_concrete_slab", -1221, Category::CONSTRUCTION);
        registry.add("minecraft:yellow_concrete", -631, Category::CONSTRUCTION);
        registry.add("minecraft:yellow_concrete_slab", -1222, Category::CONSTRUCTION);
        registry.add("minecraft:lime_concrete", -632, Category::CONSTRUCTION);
        registry.add("minecraft:lime_concrete_slab", -1223, Category::CONSTRUCTION);
        registry.add("minecraft:green_concrete", -640, Category::CONSTRUCTION);
        registry.add("minecraft:green_concrete_slab", -1224, Category::CONSTRUCTION);
        registry.add("minecraft:cyan_concrete", -636, Category::CONSTRUCTION);
        registry.add("minecraft:cyan_concrete_slab", -1225, Category::CONSTRUCTION);
        registry.add("minecraft:light_blue_concrete", -630, Category::CONSTRUCTION);
        registry.add("minecraft:light_blue_concrete_slab", -1226, Category::CONSTRUCTION);
        registry.add("minecraft:blue_concrete", -638, Category::CONSTRUCTION);
        registry.add("minecraft:blue_concrete_slab", -1227, Category::CONSTRUCTION);
        registry.add("minecraft:purple_concrete", -637, Category::CONSTRUCTION);
        registry.add("minecraft:purple_concrete_slab", -1228, Category::CONSTRUCTION);
        registry.add("minecraft:magenta_concrete", -629, Category::CONSTRUCTION);
        registry.add("minecraft:magenta_concrete_slab", -1229, Category::CONSTRUCTION);
        registry.add("minecraft:pink_concrete", -633, Category::CONSTRUCTION);
        registry.add("minecraft:pink_concrete_slab", -1230, Category::CONSTRUCTION);
        registry.add("minecraft:white_concrete_powder", 237, Category::CONSTRUCTION);
        registry.add("minecraft:light_gray_concrete_powder", -716, Category::CONSTRUCTION);
        registry.add("minecraft:gray_concrete_powder", -715, Category::CONSTRUCTION);
        registry.add("minecraft:black_concrete_powder", -723, Category::CONSTRUCTION);
        registry.add("minecraft:brown_concrete_powder", -720, Category::CONSTRUCTION);
        registry.add("minecraft:red_concrete_powder", -722, Category::CONSTRUCTION);
        registry.add("minecraft:orange_concrete_powder", -709, Category::CONSTRUCTION);
        registry.add("minecraft:yellow_concrete_powder", -712, Category::CONSTRUCTION);
        registry.add("minecraft:lime_concrete_powder", -713, Category::CONSTRUCTION);
        registry.add("minecraft:green_concrete_powder", -721, Category::CONSTRUCTION);
        registry.add("minecraft:cyan_concrete_powder", -717, Category::CONSTRUCTION);
        registry.add("minecraft:light_blue_concrete_powder", -711, Category::CONSTRUCTION);
        registry.add("minecraft:blue_concrete_powder", -719, Category::CONSTRUCTION);
        registry.add("minecraft:purple_concrete_powder", -718, Category::CONSTRUCTION);
        registry.add("minecraft:magenta_concrete_powder", -710, Category::CONSTRUCTION);
        registry.add("minecraft:pink_concrete_powder", -714, Category::CONSTRUCTION);

        registry.add("minecraft:white_dye", 413, Category::NATURE);
        registry.add("minecraft:light_gray_dye", 405, Category::NATURE);
        registry.add("minecraft:gray_dye", 406, Category::NATURE);
        registry.add("minecraft:black_dye", 398, Category::NATURE);
        registry.add("minecraft:brown_dye", 401, Category::NATURE);
        registry.add("minecraft:red_dye", 399, Category::NATURE);
        registry.add("minecraft:orange_dye", 412, Category::NATURE);
        registry.add("minecraft:yellow_dye", 409, Category::NATURE);
        registry.add("minecraft:lime_dye", 408, Category::NATURE);
        registry.add("minecraft:green_dye", 400, Category::NATURE);
        registry.add("minecraft:cyan_dye", 404, Category::NATURE);
        registry.add("minecraft:light_blue_dye", 410, Category::NATURE);
        registry.add("minecraft:blue_dye", 402, Category::NATURE);
        registry.add("minecraft:purple_dye", 403, Category::NATURE);
        registry.add("minecraft:magenta_dye", 411, Category::NATURE);
        registry.add("minecraft:pink_dye", 407, Category::NATURE);

                registry.add("minecraft:tinted_glass", -334, Category::CONSTRUCTION);
        registry.add("minecraft:glass_pane", 102, Category::CONSTRUCTION);
        registry.add("minecraft:amethyst_shard", 639, Category::ITEMS);
        registry.add("minecraft:white_stained_glass", 241, Category::CONSTRUCTION);
        registry.add("minecraft:light_gray_stained_glass", -680, Category::CONSTRUCTION);
        registry.add("minecraft:gray_stained_glass", -679, Category::CONSTRUCTION);
        registry.add("minecraft:black_stained_glass", -687, Category::CONSTRUCTION);
        registry.add("minecraft:brown_stained_glass", -684, Category::CONSTRUCTION);
        registry.add("minecraft:red_stained_glass", -686, Category::CONSTRUCTION);
        registry.add("minecraft:orange_stained_glass", -673, Category::CONSTRUCTION);
        registry.add("minecraft:yellow_stained_glass", -676, Category::CONSTRUCTION);
        registry.add("minecraft:lime_stained_glass", -677, Category::CONSTRUCTION);
        registry.add("minecraft:green_stained_glass", -685, Category::CONSTRUCTION);
        registry.add("minecraft:cyan_stained_glass", -681, Category::CONSTRUCTION);
        registry.add("minecraft:light_blue_stained_glass", -675, Category::CONSTRUCTION);
        registry.add("minecraft:blue_stained_glass", -683, Category::CONSTRUCTION);
        registry.add("minecraft:purple_stained_glass", -682, Category::CONSTRUCTION);
        registry.add("minecraft:magenta_stained_glass", -674, Category::CONSTRUCTION);
        registry.add("minecraft:pink_stained_glass", -678, Category::CONSTRUCTION);
        registry.add("minecraft:white_stained_glass_pane", 160, Category::CONSTRUCTION);
        registry.add("minecraft:light_gray_stained_glass_pane", -650, Category::CONSTRUCTION);
        registry.add("minecraft:gray_stained_glass_pane", -649, Category::CONSTRUCTION);
        registry.add("minecraft:black_stained_glass_pane", -657, Category::CONSTRUCTION);
        registry.add("minecraft:brown_stained_glass_pane", -654, Category::CONSTRUCTION);
        registry.add("minecraft:red_stained_glass_pane", -656, Category::CONSTRUCTION);
        registry.add("minecraft:orange_stained_glass_pane", -643, Category::CONSTRUCTION);
        registry.add("minecraft:yellow_stained_glass_pane", -646, Category::CONSTRUCTION);
        registry.add("minecraft:lime_stained_glass_pane", -647, Category::CONSTRUCTION);
        registry.add("minecraft:green_stained_glass_pane", -655, Category::CONSTRUCTION);
        registry.add("minecraft:cyan_stained_glass_pane", -651, Category::CONSTRUCTION);
        registry.add("minecraft:light_blue_stained_glass_pane", -645, Category::CONSTRUCTION);
        registry.add("minecraft:blue_stained_glass_pane", -653, Category::CONSTRUCTION);
        registry.add("minecraft:purple_stained_glass_pane", -652, Category::CONSTRUCTION);
        registry.add("minecraft:magenta_stained_glass_pane", -644, Category::CONSTRUCTION);
        registry.add("minecraft:pink_stained_glass_pane", -648, Category::CONSTRUCTION);



        const auto blocks = vanillaBlocks();
        for (const auto& item : registry.all()) {
            // предмет з іменем блока ставить цей блок
            if (const auto* block = blocks.find(item.name); block && !blocks.has<Crop>(*block)) {
                registry.set(item.name, PlacesBlock{block->hash});
            }
            // колоди й кора, зокрема обтесані; стовбури з Незеру не горять
            if (item.name.ends_with("_log") || item.name.ends_with("_wood")) {
                registry.set(item.name, Burns{300});
                registry.tag("minecraft:logs_that_burn", {item.name});
            }
        }
        registry.tag("minecraft:coals", {"minecraft:coal", "minecraft:charcoal"});
        // групи для рецептів
        registry.tag("minecraft:planks",
                     {"minecraft:oak_planks", "minecraft:birch_planks", "minecraft:spruce_planks",
                      "minecraft:jungle_planks", "minecraft:acacia_planks", "minecraft:dark_oak_planks",
                      "minecraft:mangrove_planks", "minecraft:poplar_planks", "minecraft:cherry_planks",
                      "minecraft:pale_oak_planks", "minecraft:bamboo_planks", "minecraft:crimson_planks",
                      "minecraft:warped_planks"});
        registry.tag("minecraft:stone_tool_materials", {"minecraft:cobblestone", "minecraft:cobbled_deepslate"});
        return registry;
    }

    const ItemRegistry& items() {
        static const auto registry = vanillaItems();
        return registry;
    }

    const std::vector<const Item*>& creativeMenu() {
        static const auto menu = [] {
            std::vector<const Item*> visible;
            for (const auto& item : items().all()) {
                if (!items().has<Hidden>(item)) {
                    visible.push_back(&item);
                }
            }
            return visible;
        }();
        return menu;
    }

    std::int16_t itemId(std::string_view name) {
        const auto* item = items().find(name);
        if (!item) {
            throw std::logic_error("такого предмета немає: " + std::string{name});
        }
        return item->id;
    }

    bool canHarvest(const Mineable& block, const Tool* tool) {
        if (block.tier == ToolTier::HAND) {
            return true;
        }
        return tool && tool->kind == block.tool && tool->tier >= block.tier;
    }

    const Item* dropOf(const BlockRegistry& blocks, const Block& block, const Tool* tool) {
        const auto* mineable = blocks.get<Mineable>(block);
        if (!mineable || !canHarvest(*mineable, tool)) {
            return nullptr;
        }
        const auto* loot = blocks.get<Loot>(block);
        return items().find(loot ? loot->item : blocks.get<BlockType>(block)->name);
    }

}  // namespace gc::world
