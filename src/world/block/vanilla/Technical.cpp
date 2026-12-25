#include "Vanilla.hpp"
#include "world/block/BlockProperties.hpp"

// те, чого немає в креативному меню: рідини, стінні таблички, службові блоки
namespace gc::world {
    using namespace properties;

    void addTechnical(BlockRegistry& registry) {
        registry.add("minecraft:acacia_double_slab", {VERTICAL_HALF}, Mineable{2.f}, Loot{"minecraft:acacia_slab"});
        registry.add("minecraft:acacia_standing_sign", {GROUND_SIGN_DIRECTION}, Mineable{1.f},
                     Loot{"minecraft:acacia_sign"}, Collision{false});
        registry.add("minecraft:acacia_wall_sign", {FACING_DIRECTION}, Mineable{1.f}, Loot{"minecraft:acacia_sign"},
                     Collision{false});
        registry.add("minecraft:air", Collision{false});
        registry.add("minecraft:allow", Mineable{0.2f}, Loot{});
        registry.add("minecraft:andesite_double_slab", {VERTICAL_HALF}, Mineable{1.5f, false},
                     Loot{"minecraft:andesite_slab"});
        registry.add("minecraft:bamboo_double_slab", {VERTICAL_HALF}, Mineable{2.f}, Loot{"minecraft:bamboo_slab"});
        registry.add("minecraft:bamboo_mosaic_double_slab", {VERTICAL_HALF}, Mineable{2.f},
                     Loot{"minecraft:bamboo_mosaic_slab"});
        registry.add("minecraft:bamboo_sapling", {AGE_BIT}, Mineable{1.f}, Loot{"minecraft:bamboo"}, Collision{false});
        registry.add("minecraft:bamboo_standing_sign", {GROUND_SIGN_DIRECTION}, Mineable{1.f},
                     Loot{"minecraft:bamboo_sign"}, Collision{false});
        registry.add("minecraft:bamboo_wall_sign", {FACING_DIRECTION}, Mineable{1.f}, Loot{"minecraft:bamboo_sign"},
                     Collision{false});
        registry.add("minecraft:barrier");
        registry.add("minecraft:birch_double_slab", {VERTICAL_HALF}, Mineable{2.f}, Loot{"minecraft:birch_slab"});
        registry.add("minecraft:birch_standing_sign", {GROUND_SIGN_DIRECTION}, Mineable{1.f},
                     Loot{"minecraft:birch_sign"}, Collision{false});
        registry.add("minecraft:birch_wall_sign", {FACING_DIRECTION}, Mineable{1.f}, Loot{"minecraft:birch_sign"},
                     Collision{false});
        registry.add("minecraft:black_candle_cake", {LIT}, Mineable{0.5f}, Loot{"minecraft:black_candle"});
        registry.add("minecraft:black_concrete_double_slab", {VERTICAL_HALF}, Mineable{1.8f, false},
                     Loot{"minecraft:black_concrete_slab"});
        registry.add("minecraft:black_wool_double_slab", {VERTICAL_HALF}, Mineable{0.8f},
                     Loot{"minecraft:black_wool_slab"});
        registry.add("minecraft:blackstone_double_slab", {VERTICAL_HALF}, Mineable{2.f, false},
                     Loot{"minecraft:blackstone_slab"});
        registry.add("minecraft:blue_candle_cake", {LIT}, Mineable{0.5f}, Loot{"minecraft:blue_candle"});
        registry.add("minecraft:blue_concrete_double_slab", {VERTICAL_HALF}, Mineable{1.8f, false},
                     Loot{"minecraft:blue_concrete_slab"});
        registry.add("minecraft:blue_wool_double_slab", {VERTICAL_HALF}, Mineable{0.8f},
                     Loot{"minecraft:blue_wool_slab"});
        registry.add("minecraft:border_block",
                     {WALL_CONNECTION_TYPE_EAST, WALL_CONNECTION_TYPE_NORTH, WALL_CONNECTION_TYPE_SOUTH,
                      WALL_CONNECTION_TYPE_WEST, WALL_POST_BIT},
                     Mineable{0.2f, false}, Loot{});
        registry.add("minecraft:brain_coral_wall_fan", {CORAL_DIRECTION}, Mineable{0.f}, Loot{}, Collision{false});
        registry.add("minecraft:brick_double_slab", {VERTICAL_HALF}, Mineable{2.f, false},
                     Loot{"minecraft:brick_slab"});
        registry.add("minecraft:brown_candle_cake", {LIT}, Mineable{0.5f}, Loot{"minecraft:brown_candle"});
        registry.add("minecraft:brown_concrete_double_slab", {VERTICAL_HALF}, Mineable{1.8f, false},
                     Loot{"minecraft:brown_concrete_slab"});
        registry.add("minecraft:brown_wool_double_slab", {VERTICAL_HALF}, Mineable{0.8f},
                     Loot{"minecraft:brown_wool_slab"});
        registry.add("minecraft:bubble_column", {DRAG_DOWN}, Mineable{0.f}, Loot{}, Collision{false});
        registry.add("minecraft:bubble_coral_wall_fan", {CORAL_DIRECTION}, Mineable{0.f}, Loot{}, Collision{false});
        registry.add("minecraft:camera", Mineable{0.f}, Loot{});
        registry.add("minecraft:candle_cake", {LIT}, Mineable{0.5f}, Loot{"minecraft:candle"});
        registry.add("minecraft:carrots", {GROWTH_7}, Mineable{0.f}, Loot{"minecraft:carrot"}, Collision{false});
        registry.add("minecraft:cave_vines", {GROWING_PLANT_AGE}, Mineable{0.f}, Loot{}, Collision{false});
        registry.add("minecraft:cave_vines_body_with_berries", {GROWING_PLANT_AGE}, Mineable{0.f},
                     Loot{"minecraft:glow_berries"}, Collision{false});
        registry.add("minecraft:cave_vines_head_with_berries", {GROWING_PLANT_AGE}, Mineable{0.f},
                     Loot{"minecraft:glow_berries"}, Collision{false});
        registry.add("minecraft:chain_command_block", {CONDITIONAL_BIT, FACING_DIRECTION});
        registry.add("minecraft:chalkboard", {DIRECTION_15}, Mineable{1.f}, Loot{}, Collision{false});
        registry.add("minecraft:cherry_double_slab", {VERTICAL_HALF}, Mineable{2.f}, Loot{"minecraft:cherry_slab"});
        registry.add("minecraft:cherry_standing_sign", {GROUND_SIGN_DIRECTION}, Mineable{1.f},
                     Loot{"minecraft:cherry_sign"}, Collision{false});
        registry.add("minecraft:cherry_wall_sign", {FACING_DIRECTION}, Mineable{1.f}, Loot{"minecraft:cherry_sign"},
                     Collision{false});
        registry.add("minecraft:cinnabar_brick_double_slab", {VERTICAL_HALF}, Mineable{1.5f, false},
                     Loot{"minecraft:cinnabar_brick_slab"});
        registry.add("minecraft:cinnabar_double_slab", {VERTICAL_HALF}, Mineable{1.5f, false},
                     Loot{"minecraft:cinnabar_slab"});
        registry.add("minecraft:client_request_placeholder_block");
        registry.add("minecraft:cobbled_deepslate_double_slab", {VERTICAL_HALF}, Mineable{3.5f, false},
                     Loot{"minecraft:cobbled_deepslate_slab"});
        registry.add("minecraft:cobblestone_double_slab", {VERTICAL_HALF}, Mineable{2.f, false},
                     Loot{"minecraft:cobblestone_slab"});
        registry.add("minecraft:cocoa", {AGE_2, DIRECTION_3}, Mineable{0.2f}, Loot{"minecraft:cocoa_beans"});
        registry.add("minecraft:command_block", {CONDITIONAL_BIT, FACING_DIRECTION});
        registry.add("minecraft:crimson_double_slab", {VERTICAL_HALF}, Mineable{2.f}, Loot{"minecraft:crimson_slab"});
        registry.add("minecraft:crimson_standing_sign", {GROUND_SIGN_DIRECTION}, Mineable{1.f},
                     Loot{"minecraft:crimson_sign"}, Collision{false});
        registry.add("minecraft:crimson_wall_sign", {FACING_DIRECTION}, Mineable{1.f}, Loot{"minecraft:crimson_sign"},
                     Collision{false});
        registry.add("minecraft:cut_red_sandstone_double_slab", {VERTICAL_HALF}, Mineable{2.f, false},
                     Loot{"minecraft:cut_red_sandstone_slab"});
        registry.add("minecraft:cut_sandstone_double_slab", {VERTICAL_HALF}, Mineable{2.f, false},
                     Loot{"minecraft:cut_sandstone_slab"});
        registry.add("minecraft:cyan_candle_cake", {LIT}, Mineable{0.5f}, Loot{"minecraft:cyan_candle"});
        registry.add("minecraft:cyan_concrete_double_slab", {VERTICAL_HALF}, Mineable{1.8f, false},
                     Loot{"minecraft:cyan_concrete_slab"});
        registry.add("minecraft:cyan_wool_double_slab", {VERTICAL_HALF}, Mineable{0.8f},
                     Loot{"minecraft:cyan_wool_slab"});
        registry.add("minecraft:dark_oak_double_slab", {VERTICAL_HALF}, Mineable{2.f}, Loot{"minecraft:dark_oak_slab"});
        registry.add("minecraft:dark_prismarine_double_slab", {VERTICAL_HALF}, Mineable{1.5f, false},
                     Loot{"minecraft:dark_prismarine_slab"});
        registry.add("minecraft:darkoak_standing_sign", {GROUND_SIGN_DIRECTION}, Mineable{1.f},
                     Loot{"minecraft:dark_oak_sign"}, Collision{false});
        registry.add("minecraft:darkoak_wall_sign", {FACING_DIRECTION}, Mineable{1.f}, Loot{"minecraft:dark_oak_sign"},
                     Collision{false});
        registry.add("minecraft:daylight_detector_inverted", {REDSTONE_SIGNAL}, Mineable{0.2f},
                     Loot{"minecraft:daylight_detector"});
        registry.add("minecraft:dead_brain_coral_wall_fan", {CORAL_DIRECTION}, Mineable{0.f}, Loot{}, Collision{false});
        registry.add("minecraft:dead_bubble_coral_wall_fan", {CORAL_DIRECTION}, Mineable{0.f}, Loot{},
                     Collision{false});
        registry.add("minecraft:dead_fire_coral_wall_fan", {CORAL_DIRECTION}, Mineable{0.f}, Loot{}, Collision{false});
        registry.add("minecraft:dead_horn_coral_wall_fan", {CORAL_DIRECTION}, Mineable{0.f}, Loot{}, Collision{false});
        registry.add("minecraft:dead_tube_coral_wall_fan", {CORAL_DIRECTION}, Mineable{0.f}, Loot{}, Collision{false});
        registry.add("minecraft:deepslate_brick_double_slab", {VERTICAL_HALF}, Mineable{3.5f, false},
                     Loot{"minecraft:deepslate_brick_slab"});
        registry.add("minecraft:deepslate_tile_double_slab", {VERTICAL_HALF}, Mineable{3.5f, false},
                     Loot{"minecraft:deepslate_tile_slab"});
        registry.add("minecraft:deny", Mineable{0.2f}, Loot{});
        registry.add("minecraft:deprecated_anvil", {CARDINAL_DIRECTION}, Mineable{5.f, false});
        registry.add("minecraft:deprecated_purpur_block_1", {PILLAR_AXIS}, Mineable{1.5f, false});
        registry.add("minecraft:deprecated_purpur_block_2", {PILLAR_AXIS}, Mineable{1.5f, false});
        registry.add("minecraft:diorite_double_slab", {VERTICAL_HALF}, Mineable{1.5f, false},
                     Loot{"minecraft:diorite_slab"});
        registry.add("minecraft:disc_press", {CARDINAL_DIRECTION}, Mineable{0.f}, Loot{});
        registry.add("minecraft:double_cut_copper_slab", {VERTICAL_HALF}, Mineable{3.f, false},
                     Loot{"minecraft:cut_copper_slab"});
        registry.add("minecraft:end_gateway", Collision{false});
        registry.add("minecraft:end_portal");
        registry.add("minecraft:end_stone_brick_double_slab", {VERTICAL_HALF}, Mineable{3.f, false},
                     Loot{"minecraft:end_stone_brick_slab"});
        registry.add("minecraft:exposed_double_cut_copper_slab", {VERTICAL_HALF}, Mineable{3.f, false},
                     Loot{"minecraft:exposed_cut_copper_slab"});
        registry.add("minecraft:fire",
                     {AGE_15, CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_UP, CONNECTION_WEST},
                     Mineable{0.f}, Loot{}, Collision{false});
        registry.add("minecraft:fire_coral_wall_fan", {CORAL_DIRECTION}, Mineable{0.f}, Loot{}, Collision{false});
        registry.add("minecraft:flowing_lava", {LIQUID_DEPTH}, Collision{false});
        registry.add("minecraft:flowing_water", {LIQUID_DEPTH}, Collision{false});
        registry.add("minecraft:frosted_ice", {AGE_3}, Mineable{0.5f}, Loot{});
        registry.add("minecraft:glowingobsidian", Mineable{35.f, false});
        registry.add("minecraft:granite_double_slab", {VERTICAL_HALF}, Mineable{1.5f, false},
                     Loot{"minecraft:granite_slab"});
        registry.add("minecraft:gray_candle_cake", {LIT}, Mineable{0.5f}, Loot{"minecraft:gray_candle"});
        registry.add("minecraft:gray_concrete_double_slab", {VERTICAL_HALF}, Mineable{1.8f, false},
                     Loot{"minecraft:gray_concrete_slab"});
        registry.add("minecraft:gray_wool_double_slab", {VERTICAL_HALF}, Mineable{0.8f},
                     Loot{"minecraft:gray_wool_slab"});
        registry.add("minecraft:green_candle_cake", {LIT}, Mineable{0.5f}, Loot{"minecraft:green_candle"});
        registry.add("minecraft:green_concrete_double_slab", {VERTICAL_HALF}, Mineable{1.8f, false},
                     Loot{"minecraft:green_concrete_slab"});
        registry.add("minecraft:green_wool_double_slab", {VERTICAL_HALF}, Mineable{0.8f},
                     Loot{"minecraft:green_wool_slab"});
        registry.add("minecraft:horn_coral_wall_fan", {CORAL_DIRECTION}, Mineable{0.f}, Loot{}, Collision{false});
        registry.add("minecraft:info_update", Mineable{1.f});
        registry.add("minecraft:info_update2", Mineable{1.f});
        registry.add("minecraft:invisible_bedrock");
        registry.add("minecraft:jigsaw", {FACING_DIRECTION, ROTATION});
        registry.add("minecraft:jungle_double_slab", {VERTICAL_HALF}, Mineable{2.f}, Loot{"minecraft:jungle_slab"});
        registry.add("minecraft:jungle_standing_sign", {GROUND_SIGN_DIRECTION}, Mineable{1.f},
                     Loot{"minecraft:jungle_sign"}, Collision{false});
        registry.add("minecraft:jungle_wall_sign", {FACING_DIRECTION}, Mineable{1.f}, Loot{"minecraft:jungle_sign"},
                     Collision{false});
        registry.add("minecraft:lava", {LIQUID_DEPTH}, Collision{false});
        registry.add("minecraft:light_block_0", Collision{false});
        registry.add("minecraft:light_block_1", Collision{false});
        registry.add("minecraft:light_block_10", Collision{false});
        registry.add("minecraft:light_block_11", Collision{false});
        registry.add("minecraft:light_block_12", Collision{false});
        registry.add("minecraft:light_block_13", Collision{false});
        registry.add("minecraft:light_block_14", Collision{false});
        registry.add("minecraft:light_block_15", Collision{false});
        registry.add("minecraft:light_block_2", Collision{false});
        registry.add("minecraft:light_block_3", Collision{false});
        registry.add("minecraft:light_block_4", Collision{false});
        registry.add("minecraft:light_block_5", Collision{false});
        registry.add("minecraft:light_block_6", Collision{false});
        registry.add("minecraft:light_block_7", Collision{false});
        registry.add("minecraft:light_block_8", Collision{false});
        registry.add("minecraft:light_block_9", Collision{false});
        registry.add("minecraft:light_blue_candle_cake", {LIT}, Mineable{0.5f}, Loot{"minecraft:light_blue_candle"});
        registry.add("minecraft:light_blue_concrete_double_slab", {VERTICAL_HALF}, Mineable{1.8f, false},
                     Loot{"minecraft:light_blue_concrete_slab"});
        registry.add("minecraft:light_blue_wool_double_slab", {VERTICAL_HALF}, Mineable{0.8f},
                     Loot{"minecraft:light_blue_wool_slab"});
        registry.add("minecraft:light_gray_candle_cake", {LIT}, Mineable{0.5f}, Loot{"minecraft:light_gray_candle"});
        registry.add("minecraft:light_gray_concrete_double_slab", {VERTICAL_HALF}, Mineable{1.8f, false},
                     Loot{"minecraft:light_gray_concrete_slab"});
        registry.add("minecraft:light_gray_wool_double_slab", {VERTICAL_HALF}, Mineable{0.8f},
                     Loot{"minecraft:light_gray_wool_slab"});
        registry.add("minecraft:lime_candle_cake", {LIT}, Mineable{0.5f}, Loot{"minecraft:lime_candle"});
        registry.add("minecraft:lime_concrete_double_slab", {VERTICAL_HALF}, Mineable{1.8f, false},
                     Loot{"minecraft:lime_concrete_slab"});
        registry.add("minecraft:lime_wool_double_slab", {VERTICAL_HALF}, Mineable{0.8f},
                     Loot{"minecraft:lime_wool_slab"});
        registry.add("minecraft:lit_blast_furnace", {CARDINAL_DIRECTION}, Mineable{3.5f, false},
                     Loot{"minecraft:blast_furnace"});
        registry.add("minecraft:lit_deepslate_redstone_ore", Mineable{4.5f, false}, Loot{"minecraft:redstone"});
        registry.add("minecraft:lit_furnace", {CARDINAL_DIRECTION}, Mineable{3.5f, false}, Loot{"minecraft:furnace"});
        registry.add("minecraft:lit_redstone_lamp", Mineable{0.3f}, Loot{"minecraft:redstone_lamp"});
        registry.add("minecraft:lit_redstone_ore", Mineable{3.f, false}, Loot{"minecraft:redstone"});
        registry.add("minecraft:lit_smoker", {CARDINAL_DIRECTION}, Mineable{3.5f, false}, Loot{"minecraft:smoker"});
        registry.add("minecraft:magenta_candle_cake", {LIT}, Mineable{0.5f}, Loot{"minecraft:magenta_candle"});
        registry.add("minecraft:magenta_concrete_double_slab", {VERTICAL_HALF}, Mineable{1.8f, false},
                     Loot{"minecraft:magenta_concrete_slab"});
        registry.add("minecraft:magenta_wool_double_slab", {VERTICAL_HALF}, Mineable{0.8f},
                     Loot{"minecraft:magenta_wool_slab"});
        registry.add("minecraft:mangrove_double_slab", {VERTICAL_HALF}, Mineable{2.f}, Loot{"minecraft:mangrove_slab"});
        registry.add("minecraft:mangrove_standing_sign", {GROUND_SIGN_DIRECTION}, Mineable{1.f},
                     Loot{"minecraft:mangrove_sign"}, Collision{false});
        registry.add("minecraft:mangrove_wall_sign", {FACING_DIRECTION}, Mineable{1.f}, Loot{"minecraft:mangrove_sign"},
                     Collision{false});
        registry.add("minecraft:melon_stem", {FACING_DIRECTION, GROWTH_7}, Mineable{0.f}, Loot{"minecraft:melon_seeds"},
                     Collision{false});
        registry.add("minecraft:mossy_cobblestone_double_slab", {VERTICAL_HALF}, Mineable{2.f, false},
                     Loot{"minecraft:mossy_cobblestone_slab"});
        registry.add("minecraft:mossy_stone_brick_double_slab", {VERTICAL_HALF}, Mineable{1.5f, false},
                     Loot{"minecraft:mossy_stone_brick_slab"});
        registry.add("minecraft:moving_block", Collision{false});
        registry.add("minecraft:mud_brick_double_slab", {VERTICAL_HALF}, Mineable{1.5f, false},
                     Loot{"minecraft:mud_brick_slab"});
        registry.add("minecraft:nether_brick_double_slab", {VERTICAL_HALF}, Mineable{2.f, false},
                     Loot{"minecraft:nether_brick_slab"});
        registry.add("minecraft:netherreactor", Mineable{3.f, false}, Loot{});  // випадкове: diamond, iron_ingot
        registry.add("minecraft:normal_stone_double_slab", {VERTICAL_HALF}, Mineable{2.f, false},
                     Loot{"minecraft:normal_stone_slab"});
        registry.add("minecraft:oak_double_slab", {VERTICAL_HALF}, Mineable{2.f}, Loot{"minecraft:oak_slab"});
        registry.add("minecraft:orange_candle_cake", {LIT}, Mineable{0.5f}, Loot{"minecraft:orange_candle"});
        registry.add("minecraft:orange_concrete_double_slab", {VERTICAL_HALF}, Mineable{1.8f, false},
                     Loot{"minecraft:orange_concrete_slab"});
        registry.add("minecraft:orange_wool_double_slab", {VERTICAL_HALF}, Mineable{0.8f},
                     Loot{"minecraft:orange_wool_slab"});
        registry.add("minecraft:oxidized_double_cut_copper_slab", {VERTICAL_HALF}, Mineable{3.f, false},
                     Loot{"minecraft:oxidized_cut_copper_slab"});
        registry.add("minecraft:pale_oak_double_slab", {VERTICAL_HALF}, Mineable{2.f}, Loot{"minecraft:pale_oak_slab"});
        registry.add("minecraft:pale_oak_standing_sign", {GROUND_SIGN_DIRECTION}, Mineable{1.f},
                     Loot{"minecraft:pale_oak_sign"}, Collision{false});
        registry.add("minecraft:pale_oak_wall_sign", {FACING_DIRECTION}, Mineable{1.f}, Loot{"minecraft:pale_oak_sign"},
                     Collision{false});
        registry.add("minecraft:petrified_oak_double_slab", {VERTICAL_HALF}, Mineable{2.f, false},
                     Loot{"minecraft:oak_slab"});
        registry.add("minecraft:petrified_oak_slab", {VERTICAL_HALF}, Mineable{2.f, false}, Loot{"minecraft:oak_slab"});
        registry.add("minecraft:pink_candle_cake", {LIT}, Mineable{0.5f}, Loot{"minecraft:pink_candle"});
        registry.add("minecraft:pink_concrete_double_slab", {VERTICAL_HALF}, Mineable{1.8f, false},
                     Loot{"minecraft:pink_concrete_slab"});
        registry.add("minecraft:pink_wool_double_slab", {VERTICAL_HALF}, Mineable{0.8f},
                     Loot{"minecraft:pink_wool_slab"});
        registry.add("minecraft:piston_arm_collision", {FACING_DIRECTION}, Mineable{1.5f}, Loot{}, Collision{false});
        registry.add("minecraft:pitcher_crop", {GROWTH_7, UPPER_BLOCK_BIT}, Mineable{0.f},
                     Loot{});  // випадкове: pitcher_plant, pitcher_pod
        registry.add("minecraft:polished_andesite_double_slab", {VERTICAL_HALF}, Mineable{1.5f, false},
                     Loot{"minecraft:polished_andesite_slab"});
        registry.add("minecraft:polished_blackstone_brick_double_slab", {VERTICAL_HALF}, Mineable{2.f, false},
                     Loot{"minecraft:polished_blackstone_brick_slab"});
        registry.add("minecraft:polished_blackstone_double_slab", {VERTICAL_HALF}, Mineable{2.f, false},
                     Loot{"minecraft:polished_blackstone_slab"});
        registry.add("minecraft:polished_cinnabar_double_slab", {VERTICAL_HALF}, Mineable{1.5f, false},
                     Loot{"minecraft:polished_cinnabar_slab"});
        registry.add("minecraft:polished_deepslate_double_slab", {VERTICAL_HALF}, Mineable{3.5f, false},
                     Loot{"minecraft:polished_deepslate_slab"});
        registry.add("minecraft:polished_diorite_double_slab", {VERTICAL_HALF}, Mineable{1.5f, false},
                     Loot{"minecraft:polished_diorite_slab"});
        registry.add("minecraft:polished_granite_double_slab", {VERTICAL_HALF}, Mineable{1.5f, false},
                     Loot{"minecraft:polished_granite_slab"});
        registry.add("minecraft:polished_sulfur_double_slab", {VERTICAL_HALF}, Mineable{1.5f, false},
                     Loot{"minecraft:polished_sulfur_slab"});
        registry.add("minecraft:polished_tuff_double_slab", {VERTICAL_HALF}, Mineable{1.5f, false},
                     Loot{"minecraft:polished_tuff_slab"});
        registry.add("minecraft:poplar_double_slab", {VERTICAL_HALF}, Mineable{2.f}, Loot{"minecraft:poplar_slab"});
        registry.add("minecraft:poplar_standing_sign", {GROUND_SIGN_DIRECTION}, Mineable{1.f},
                     Loot{"minecraft:poplar_sign"}, Collision{false});
        registry.add("minecraft:poplar_wall_sign", {FACING_DIRECTION}, Mineable{1.f}, Loot{"minecraft:poplar_sign"},
                     Collision{false});
        registry.add("minecraft:portal", {PORTAL_AXIS}, Collision{false});
        registry.add("minecraft:potatoes", {GROWTH_7}, Mineable{0.f}, Loot{},
                     Collision{false});  // випадкове: potato, poisonous_potato
        registry.add("minecraft:powder_snow", Mineable{0.25f}, Loot{}, Collision{false});
        registry.add("minecraft:powered_comparator", {CARDINAL_DIRECTION, OUTPUT_LIT_BIT, OUTPUT_SUBTRACT_BIT},
                     Mineable{0.f}, Loot{"minecraft:comparator"});
        registry.add("minecraft:powered_repeater", {CARDINAL_DIRECTION, REPEATER_DELAY}, Mineable{0.f},
                     Loot{"minecraft:repeater"});
        registry.add("minecraft:prismarine_brick_double_slab", {VERTICAL_HALF}, Mineable{1.5f, false},
                     Loot{"minecraft:prismarine_brick_slab"});
        registry.add("minecraft:prismarine_double_slab", {VERTICAL_HALF}, Mineable{1.5f, false},
                     Loot{"minecraft:prismarine_slab"});
        registry.add("minecraft:pumpkin_stem", {FACING_DIRECTION, GROWTH_7}, Mineable{0.f},
                     Loot{"minecraft:pumpkin_seeds"}, Collision{false});
        registry.add("minecraft:purple_candle_cake", {LIT}, Mineable{0.5f}, Loot{"minecraft:purple_candle"});
        registry.add("minecraft:purple_concrete_double_slab", {VERTICAL_HALF}, Mineable{1.8f, false},
                     Loot{"minecraft:purple_concrete_slab"});
        registry.add("minecraft:purple_wool_double_slab", {VERTICAL_HALF}, Mineable{0.8f},
                     Loot{"minecraft:purple_wool_slab"});
        registry.add("minecraft:purpur_double_slab", {VERTICAL_HALF}, Mineable{2.f, false},
                     Loot{"minecraft:purpur_slab"});
        registry.add("minecraft:quartz_double_slab", {VERTICAL_HALF}, Mineable{2.f, false},
                     Loot{"minecraft:quartz_slab"});
        registry.add("minecraft:red_candle_cake", {LIT}, Mineable{0.5f}, Loot{"minecraft:red_candle"});
        registry.add("minecraft:red_concrete_double_slab", {VERTICAL_HALF}, Mineable{1.8f, false},
                     Loot{"minecraft:red_concrete_slab"});
        registry.add("minecraft:red_nether_brick_double_slab", {VERTICAL_HALF}, Mineable{2.f, false},
                     Loot{"minecraft:red_nether_brick_slab"});
        registry.add("minecraft:red_sandstone_double_slab", {VERTICAL_HALF}, Mineable{2.f, false},
                     Loot{"minecraft:red_sandstone_slab"});
        registry.add("minecraft:red_wool_double_slab", {VERTICAL_HALF}, Mineable{0.8f},
                     Loot{"minecraft:red_wool_slab"});
        registry.add("minecraft:redstone_wire",
                     {REDSTONE_EAST, REDSTONE_NORTH, REDSTONE_SIGNAL, REDSTONE_SOUTH, REDSTONE_WEST}, Mineable{0.f},
                     Loot{"minecraft:redstone"}, Collision{false});
        registry.add("minecraft:reeds", {AGE_15}, Mineable{0.f}, Loot{"minecraft:sugar_cane"}, Collision{false});
        registry.add("minecraft:repeating_command_block", {CONDITIONAL_BIT, FACING_DIRECTION});
        registry.add("minecraft:reserved6", Mineable{0.f});
        registry.add("minecraft:resin_brick_double_slab", {VERTICAL_HALF}, Mineable{1.5f, false},
                     Loot{"minecraft:resin_brick_slab"});
        registry.add("minecraft:sandstone_double_slab", {VERTICAL_HALF}, Mineable{2.f, false},
                     Loot{"minecraft:sandstone_slab"});
        registry.add("minecraft:smooth_quartz_double_slab", {VERTICAL_HALF}, Mineable{2.f, false},
                     Loot{"minecraft:smooth_quartz_slab"});
        registry.add("minecraft:smooth_red_sandstone_double_slab", {VERTICAL_HALF}, Mineable{2.f, false},
                     Loot{"minecraft:smooth_red_sandstone_slab"});
        registry.add("minecraft:smooth_sandstone_double_slab", {VERTICAL_HALF}, Mineable{2.f, false},
                     Loot{"minecraft:smooth_sandstone_slab"});
        registry.add("minecraft:smooth_stone_double_slab", {VERTICAL_HALF}, Mineable{2.f, false},
                     Loot{"minecraft:smooth_stone_slab"});
        registry.add("minecraft:soul_fire", {AGE_15}, Mineable{0.f}, Loot{}, Collision{false});
        registry.add("minecraft:spruce_double_slab", {VERTICAL_HALF}, Mineable{2.f}, Loot{"minecraft:spruce_slab"});
        registry.add("minecraft:spruce_standing_sign", {GROUND_SIGN_DIRECTION}, Mineable{1.f},
                     Loot{"minecraft:spruce_sign"}, Collision{false});
        registry.add("minecraft:spruce_wall_sign", {FACING_DIRECTION}, Mineable{1.f}, Loot{"minecraft:spruce_sign"},
                     Collision{false});
        registry.add("minecraft:standing_banner", {GROUND_SIGN_DIRECTION}, Mineable{1.f}, Loot{"minecraft:banner"},
                     Collision{false});
        registry.add("minecraft:standing_sign", {GROUND_SIGN_DIRECTION}, Mineable{1.f}, Loot{"minecraft:oak_sign"},
                     Collision{false});
        registry.add("minecraft:sticky_piston_arm_collision", {FACING_DIRECTION}, Mineable{1.5f}, Loot{},
                     Collision{false});
        registry.add("minecraft:stone_brick_double_slab", {VERTICAL_HALF}, Mineable{2.f, false},
                     Loot{"minecraft:stone_brick_slab"});
        registry.add("minecraft:stonecutter", Mineable{3.5f, false});
        registry.add("minecraft:structure_block", {STRUCTURE_BLOCK_TYPE});
        registry.add("minecraft:structure_void", Mineable{0.f}, Collision{false});
        registry.add("minecraft:sulfur_brick_double_slab", {VERTICAL_HALF}, Mineable{1.5f, false},
                     Loot{"minecraft:sulfur_brick_slab"});
        registry.add("minecraft:sulfur_double_slab", {VERTICAL_HALF}, Mineable{1.5f, false},
                     Loot{"minecraft:sulfur_slab"});
        registry.add("minecraft:sweet_berry_bush", {GROWTH_7}, Mineable{0.f}, Loot{"minecraft:sweet_berries"},
                     Collision{false});
        registry.add("minecraft:torchflower_crop", {GROWTH_7}, Mineable{0.f}, Loot{"minecraft:torchflower_seeds"},
                     Collision{false});
        registry.add("minecraft:trip_wire",
                     {ATTACHED_BIT, DISARMED_BIT, CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST,
                      POWERED_BIT, SUSPENDED_BIT},
                     Mineable{0.f}, Loot{"minecraft:string"}, Collision{false});
        registry.add("minecraft:tube_coral_wall_fan", {CORAL_DIRECTION}, Mineable{0.f}, Loot{}, Collision{false});
        registry.add("minecraft:tuff_brick_double_slab", {VERTICAL_HALF}, Mineable{1.5f, false},
                     Loot{"minecraft:tuff_brick_slab"});
        registry.add("minecraft:tuff_double_slab", {VERTICAL_HALF}, Mineable{1.5f, false}, Loot{"minecraft:tuff_slab"});
        registry.add("minecraft:unknown", Mineable{0.f});
        registry.add("minecraft:unlit_redstone_torch", {TORCH_FACING_DIRECTION}, Mineable{0.f},
                     Loot{"minecraft:redstone_torch"}, Collision{false});
        registry.add("minecraft:unpowered_comparator", {CARDINAL_DIRECTION, OUTPUT_LIT_BIT, OUTPUT_SUBTRACT_BIT},
                     Mineable{0.f}, Loot{"minecraft:comparator"});
        registry.add("minecraft:unpowered_repeater", {CARDINAL_DIRECTION, REPEATER_DELAY}, Mineable{0.f},
                     Loot{"minecraft:repeater"});
        registry.add("minecraft:wall_banner", {FACING_DIRECTION}, Mineable{1.f}, Loot{"minecraft:banner"},
                     Collision{false});
        registry.add("minecraft:wall_sign", {FACING_DIRECTION}, Mineable{1.f}, Loot{"minecraft:oak_sign"},
                     Collision{false});
        registry.add("minecraft:warped_double_slab", {VERTICAL_HALF}, Mineable{2.f}, Loot{"minecraft:warped_slab"});
        registry.add("minecraft:warped_standing_sign", {GROUND_SIGN_DIRECTION}, Mineable{1.f},
                     Loot{"minecraft:warped_sign"}, Collision{false});
        registry.add("minecraft:warped_wall_sign", {FACING_DIRECTION}, Mineable{1.f}, Loot{"minecraft:warped_sign"},
                     Collision{false});
        registry.add("minecraft:water", {LIQUID_DEPTH}, Collision{false});
        registry.add("minecraft:waxed_double_cut_copper_slab", {VERTICAL_HALF}, Mineable{3.f, false},
                     Loot{"minecraft:waxed_cut_copper_slab"});
        registry.add("minecraft:waxed_exposed_double_cut_copper_slab", {VERTICAL_HALF}, Mineable{3.f, false},
                     Loot{"minecraft:waxed_exposed_cut_copper_slab"});
        registry.add("minecraft:waxed_oxidized_double_cut_copper_slab", {VERTICAL_HALF}, Mineable{3.f, false},
                     Loot{"minecraft:waxed_oxidized_cut_copper_slab"});
        registry.add("minecraft:waxed_weathered_double_cut_copper_slab", {VERTICAL_HALF}, Mineable{3.f, false},
                     Loot{"minecraft:waxed_weathered_cut_copper_slab"});
        registry.add("minecraft:weathered_double_cut_copper_slab", {VERTICAL_HALF}, Mineable{3.f, false},
                     Loot{"minecraft:weathered_cut_copper_slab"});
        registry.add("minecraft:white_candle_cake", {LIT}, Mineable{0.5f}, Loot{"minecraft:white_candle"});
        registry.add("minecraft:white_concrete_double_slab", {VERTICAL_HALF}, Mineable{1.8f, false},
                     Loot{"minecraft:white_concrete_slab"});
        registry.add("minecraft:white_wool_double_slab", {VERTICAL_HALF}, Mineable{0.8f},
                     Loot{"minecraft:white_wool_slab"});
        registry.add("minecraft:yellow_candle_cake", {LIT}, Mineable{0.5f}, Loot{"minecraft:yellow_candle"});
        registry.add("minecraft:yellow_concrete_double_slab", {VERTICAL_HALF}, Mineable{1.8f, false},
                     Loot{"minecraft:yellow_concrete_slab"});
        registry.add("minecraft:yellow_wool_double_slab", {VERTICAL_HALF}, Mineable{0.8f},
                     Loot{"minecraft:yellow_wool_slab"});
    }
}  // namespace gc::world
