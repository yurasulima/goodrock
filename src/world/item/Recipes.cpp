#include "Recipes.hpp"

#include <algorithm>
#include <stdexcept>
#include <string>
#include <utility>

#include "Items.hpp"

namespace gc::world {
    namespace {
        constexpr Tag PLANKS{"minecraft:planks"};
        constexpr Tag STONES{"minecraft:stone_tool_materials"};
        constexpr Tag LOGS{"minecraft:logs_that_burn"};
        constexpr Tag COALS{"minecraft:coals"};
        // чотири блоки квадратом
        struct Square {
            const char* result;
            int count;
            const char* block;
        };
        constexpr Square SQUARES[]{
                {"minecraft:cut_sandstone", 4, "minecraft:sandstone"},
                {"minecraft:red_sandstone", 1, "minecraft:red_sand"},
                {"minecraft:cut_red_sandstone", 4, "minecraft:red_sandstone"},
                {"minecraft:polished_granite", 4, "minecraft:granite"},
                {"minecraft:polished_diorite", 4, "minecraft:diorite"},
                {"minecraft:polished_andesite", 4, "minecraft:andesite"},
                {"minecraft:nether_brick", 1, "minecraft:netherbrick"},
                {"minecraft:polished_blackstone", 4, "minecraft:blackstone"},
                {"minecraft:polished_blackstone_bricks", 4, "minecraft:polished_blackstone"},
                {"minecraft:polished_deepslate", 4, "minecraft:cobbled_deepslate"},
                {"minecraft:deepslate_tiles", 4, "minecraft:deepslate_bricks"},
                {"minecraft:deepslate_bricks", 4, "minecraft:polished_deepslate"},
                {"minecraft:polished_tuff", 4, "minecraft:tuff"},
                {"minecraft:tuff_bricks", 4, "minecraft:polished_tuff"},
                {"minecraft:polished_cinnabar", 4, "minecraft:cinnabar"},
                {"minecraft:cinnabar_bricks", 4, "minecraft:polished_cinnabar"},
                {"minecraft:polished_sulfur", 4, "minecraft:sulfur"},
                {"minecraft:sulfur_bricks", 4, "minecraft:polished_sulfur"},
                {"minecraft:polished_calcite", 4, "minecraft:calcite"},
                {"minecraft:polished_calcite_bricks", 4, "minecraft:polished_calcite"},
                {"minecraft:snow_bricks", 4, "minecraft:snow"},
        };
        // сухий бетон і барвник, який дає йому колір
        struct PowderOf {
            const char* powder;
            const char* dye;
        };
        constexpr PowderOf POWDERS[]{
            {"minecraft:white_concrete_powder", "minecraft:white_dye"},
            {"minecraft:light_gray_concrete_powder", "minecraft:light_gray_dye"},
            {"minecraft:gray_concrete_powder", "minecraft:gray_dye"},
            {"minecraft:black_concrete_powder", "minecraft:black_dye"},
            {"minecraft:brown_concrete_powder", "minecraft:brown_dye"},
            {"minecraft:red_concrete_powder", "minecraft:red_dye"},
            {"minecraft:orange_concrete_powder", "minecraft:orange_dye"},
            {"minecraft:yellow_concrete_powder", "minecraft:yellow_dye"},
            {"minecraft:lime_concrete_powder", "minecraft:lime_dye"},
            {"minecraft:green_concrete_powder", "minecraft:green_dye"},
            {"minecraft:cyan_concrete_powder", "minecraft:cyan_dye"},
            {"minecraft:light_blue_concrete_powder", "minecraft:light_blue_dye"},
            {"minecraft:blue_concrete_powder", "minecraft:blue_dye"},
            {"minecraft:purple_concrete_powder", "minecraft:purple_dye"},
            {"minecraft:magenta_concrete_powder", "minecraft:magenta_dye"},
            {"minecraft:pink_concrete_powder", "minecraft:pink_dye"},
    };


                // кольорове скло, панель із нього й барвник
        struct GlassOf {
            const char* glass;
            const char* pane;
            const char* dye;
        };
        constexpr GlassOf STAINED_GLASS[]{
                {"minecraft:white_stained_glass", "minecraft:white_stained_glass_pane", "minecraft:white_dye"},
                {"minecraft:light_gray_stained_glass", "minecraft:light_gray_stained_glass_pane", "minecraft:light_gray_dye"},
                {"minecraft:gray_stained_glass", "minecraft:gray_stained_glass_pane", "minecraft:gray_dye"},
                {"minecraft:black_stained_glass", "minecraft:black_stained_glass_pane", "minecraft:black_dye"},
                {"minecraft:brown_stained_glass", "minecraft:brown_stained_glass_pane", "minecraft:brown_dye"},
                {"minecraft:red_stained_glass", "minecraft:red_stained_glass_pane", "minecraft:red_dye"},
                {"minecraft:orange_stained_glass", "minecraft:orange_stained_glass_pane", "minecraft:orange_dye"},
                {"minecraft:yellow_stained_glass", "minecraft:yellow_stained_glass_pane", "minecraft:yellow_dye"},
                {"minecraft:lime_stained_glass", "minecraft:lime_stained_glass_pane", "minecraft:lime_dye"},
                {"minecraft:green_stained_glass", "minecraft:green_stained_glass_pane", "minecraft:green_dye"},
                {"minecraft:cyan_stained_glass", "minecraft:cyan_stained_glass_pane", "minecraft:cyan_dye"},
                {"minecraft:light_blue_stained_glass", "minecraft:light_blue_stained_glass_pane", "minecraft:light_blue_dye"},
                {"minecraft:blue_stained_glass", "minecraft:blue_stained_glass_pane", "minecraft:blue_dye"},
                {"minecraft:purple_stained_glass", "minecraft:purple_stained_glass_pane", "minecraft:purple_dye"},
                {"minecraft:magenta_stained_glass", "minecraft:magenta_stained_glass_pane", "minecraft:magenta_dye"},
                {"minecraft:pink_stained_glass", "minecraft:pink_stained_glass_pane", "minecraft:pink_dye"},
        };


        [[noreturn]] void fail(Result result, std::string_view why) {
            throw std::logic_error("рецепт " + std::string{result.item} + ": " + std::string{why});
        }

        // сходинки й блок, з якого їх роблять
        struct StairsOf {
            const char *stairs;
            const char *block;
        };

        constexpr StairsOf STAIRS[]{
            {"minecraft:oak_stairs", "minecraft:oak_planks"},
            {"minecraft:spruce_stairs", "minecraft:spruce_planks"},
            {"minecraft:birch_stairs", "minecraft:birch_planks"},
            {"minecraft:jungle_stairs", "minecraft:jungle_planks"},
            {"minecraft:acacia_stairs", "minecraft:acacia_planks"},
            {"minecraft:dark_oak_stairs", "minecraft:dark_oak_planks"},
            {"minecraft:mangrove_stairs", "minecraft:mangrove_planks"},
            {"minecraft:poplar_stairs", "minecraft:poplar_planks"},
            {"minecraft:cherry_stairs", "minecraft:cherry_planks"},
            {"minecraft:pale_oak_stairs", "minecraft:pale_oak_planks"},
            {"minecraft:bamboo_stairs", "minecraft:bamboo_planks"},
            {"minecraft:bamboo_mosaic_stairs", "minecraft:bamboo_mosaic"},
            {"minecraft:crimson_stairs", "minecraft:crimson_planks"},
            {"minecraft:warped_stairs", "minecraft:warped_planks"},
            {"minecraft:stone_stairs", "minecraft:cobblestone"},
            {"minecraft:normal_stone_stairs", "minecraft:stone"},
            {"minecraft:mossy_cobblestone_stairs", "minecraft:mossy_cobblestone"},
            {"minecraft:stone_brick_stairs", "minecraft:stone_bricks"},
            {"minecraft:brick_stairs", "minecraft:brick_block"},
            {"minecraft:sandstone_stairs", "minecraft:sandstone"},
            {"minecraft:cobbled_deepslate_stairs", "minecraft:cobbled_deepslate"},
            {"minecraft:white_wool_stairs", "minecraft:white_wool"},
            {"minecraft:light_gray_wool_stairs", "minecraft:light_gray_wool"},
            {"minecraft:gray_wool_stairs", "minecraft:gray_wool"},
            {"minecraft:black_wool_stairs", "minecraft:black_wool"},
            {"minecraft:brown_wool_stairs", "minecraft:brown_wool"},
            {"minecraft:red_wool_stairs", "minecraft:red_wool"},
            {"minecraft:orange_wool_stairs", "minecraft:orange_wool"},
            {"minecraft:yellow_wool_stairs", "minecraft:yellow_wool"},
            {"minecraft:lime_wool_stairs", "minecraft:lime_wool"},
            {"minecraft:green_wool_stairs", "minecraft:green_wool"},
            {"minecraft:cyan_wool_stairs", "minecraft:cyan_wool"},
            {"minecraft:light_blue_wool_stairs", "minecraft:light_blue_wool"},
            {"minecraft:blue_wool_stairs", "minecraft:blue_wool"},
            {"minecraft:purple_wool_stairs", "minecraft:purple_wool"},
            {"minecraft:magenta_wool_stairs", "minecraft:magenta_wool"},
            {"minecraft:pink_wool_stairs", "minecraft:pink_wool"},
            {"minecraft:white_concrete_stairs", "minecraft:white_concrete"},
            {"minecraft:light_gray_concrete_stairs", "minecraft:light_gray_concrete"},
            {"minecraft:gray_concrete_stairs", "minecraft:gray_concrete"},
            {"minecraft:black_concrete_stairs", "minecraft:black_concrete"},
            {"minecraft:brown_concrete_stairs", "minecraft:brown_concrete"},
            {"minecraft:red_concrete_stairs", "minecraft:red_concrete"},
            {"minecraft:orange_concrete_stairs", "minecraft:orange_concrete"},
            {"minecraft:yellow_concrete_stairs", "minecraft:yellow_concrete"},
            {"minecraft:lime_concrete_stairs", "minecraft:lime_concrete"},
            {"minecraft:green_concrete_stairs", "minecraft:green_concrete"},
            {"minecraft:cyan_concrete_stairs", "minecraft:cyan_concrete"},
            {"minecraft:light_blue_concrete_stairs", "minecraft:light_blue_concrete"},
            {"minecraft:blue_concrete_stairs", "minecraft:blue_concrete"},
            {"minecraft:purple_concrete_stairs", "minecraft:purple_concrete"},
            {"minecraft:magenta_concrete_stairs", "minecraft:magenta_concrete"},
            {"minecraft:pink_concrete_stairs", "minecraft:pink_concrete"},
            {"minecraft:mossy_stone_brick_stairs", "minecraft:mossy_stone_bricks"},
            {"minecraft:smooth_sandstone_stairs", "minecraft:smooth_sandstone"},
            {"minecraft:red_sandstone_stairs", "minecraft:red_sandstone"},
            {"minecraft:smooth_red_sandstone_stairs", "minecraft:smooth_red_sandstone"},
            {"minecraft:granite_stairs", "minecraft:granite"},
            {"minecraft:polished_granite_stairs", "minecraft:polished_granite"},
            {"minecraft:diorite_stairs", "minecraft:diorite"},
            {"minecraft:polished_diorite_stairs", "minecraft:polished_diorite"},
            {"minecraft:andesite_stairs", "minecraft:andesite"},
            {"minecraft:polished_andesite_stairs", "minecraft:polished_andesite"},
            {"minecraft:nether_brick_stairs", "minecraft:nether_brick"},
            {"minecraft:red_nether_brick_stairs", "minecraft:red_nether_brick"},
            {"minecraft:quartz_stairs", "minecraft:quartz_block"},
            {"minecraft:smooth_quartz_stairs", "minecraft:smooth_quartz"},
            {"minecraft:purpur_stairs", "minecraft:purpur_block"},
            {"minecraft:prismarine_stairs", "minecraft:prismarine"},
            {"minecraft:dark_prismarine_stairs", "minecraft:dark_prismarine"},
            {"minecraft:blackstone_stairs", "minecraft:blackstone"},
            {"minecraft:polished_blackstone_stairs", "minecraft:polished_blackstone"},
            {"minecraft:polished_blackstone_brick_stairs", "minecraft:polished_blackstone_bricks"},
            {"minecraft:polished_deepslate_stairs", "minecraft:polished_deepslate"},
            {"minecraft:deepslate_tile_stairs", "minecraft:deepslate_tiles"},
            {"minecraft:deepslate_brick_stairs", "minecraft:deepslate_bricks"},
            {"minecraft:tuff_stairs", "minecraft:tuff"},
            {"minecraft:polished_tuff_stairs", "minecraft:polished_tuff"},
            {"minecraft:tuff_brick_stairs", "minecraft:tuff_bricks"},
            {"minecraft:cinnabar_stairs", "minecraft:cinnabar"},
            {"minecraft:polished_cinnabar_stairs", "minecraft:polished_cinnabar"},
            {"minecraft:cinnabar_brick_stairs", "minecraft:cinnabar_bricks"},
            {"minecraft:sulfur_stairs", "minecraft:sulfur"},
            {"minecraft:polished_sulfur_stairs", "minecraft:polished_sulfur"},
            {"minecraft:sulfur_brick_stairs", "minecraft:sulfur_bricks"},
            {"minecraft:calcite_stairs", "minecraft:calcite"},
            {"minecraft:polished_calcite_stairs", "minecraft:polished_calcite"},
            {"minecraft:polished_calcite_brick_stairs", "minecraft:polished_calcite_bricks"},
            {"minecraft:mud_brick_stairs", "minecraft:mud_bricks"},
            {"minecraft:packed_ice_brick_stairs", "minecraft:packed_ice_bricks"},
            {"minecraft:snow_brick_stairs", "minecraft:snow_bricks"},
            {"minecraft:resin_brick_stairs", "minecraft:resin_bricks"},
            {"minecraft:cut_copper_stairs", "minecraft:cut_copper"},
            {"minecraft:exposed_cut_copper_stairs", "minecraft:exposed_cut_copper"},
            {"minecraft:weathered_cut_copper_stairs", "minecraft:weathered_cut_copper"},
            {"minecraft:oxidized_cut_copper_stairs", "minecraft:oxidized_cut_copper"},
            {"minecraft:waxed_cut_copper_stairs", "minecraft:waxed_cut_copper"},
            {"minecraft:waxed_exposed_cut_copper_stairs", "minecraft:waxed_exposed_cut_copper"},
            {"minecraft:waxed_weathered_cut_copper_stairs", "minecraft:waxed_weathered_cut_copper"},
            {"minecraft:waxed_oxidized_cut_copper_stairs", "minecraft:waxed_oxidized_cut_copper"},
            {"minecraft:end_brick_stairs", "minecraft:end_bricks"},
            {"minecraft:prismarine_bricks_stairs", "minecraft:prismarine_bricks"},
        };


        // полублок і блок, з якого його роблять
        struct SlabOf {
            const char *slab;
            const char *block;
        };

        constexpr SlabOf SLABS[]{
            {"minecraft:oak_slab", "minecraft:oak_planks"},
            {"minecraft:spruce_slab", "minecraft:spruce_planks"},
            {"minecraft:birch_slab", "minecraft:birch_planks"},
            {"minecraft:jungle_slab", "minecraft:jungle_planks"},
            {"minecraft:acacia_slab", "minecraft:acacia_planks"},
            {"minecraft:dark_oak_slab", "minecraft:dark_oak_planks"},
            {"minecraft:cobblestone_slab", "minecraft:cobblestone"},
            {"minecraft:normal_stone_slab", "minecraft:stone"},
            {"minecraft:smooth_stone_slab", "minecraft:smooth_stone"},
            {"minecraft:mossy_cobblestone_slab", "minecraft:mossy_cobblestone"},
            {"minecraft:stone_brick_slab", "minecraft:stone_bricks"},
            {"minecraft:brick_slab", "minecraft:brick_block"},
            {"minecraft:sandstone_slab", "minecraft:sandstone"},
            {"minecraft:cobbled_deepslate_slab", "minecraft:cobbled_deepslate"},
            {"minecraft:mangrove_slab", "minecraft:mangrove_planks"},
            {"minecraft:poplar_slab", "minecraft:poplar_planks"},
            {"minecraft:cherry_slab", "minecraft:cherry_planks"},
            {"minecraft:pale_oak_slab", "minecraft:pale_oak_planks"},
            {"minecraft:bamboo_slab", "minecraft:bamboo_planks"},
            {"minecraft:bamboo_mosaic_slab", "minecraft:bamboo_mosaic"},
            {"minecraft:mossy_stone_brick_slab", "minecraft:mossy_stone_bricks"},
            {"minecraft:cut_sandstone_slab", "minecraft:cut_sandstone"},
            {"minecraft:smooth_sandstone_slab", "minecraft:smooth_sandstone"},
            {"minecraft:red_sandstone_slab", "minecraft:red_sandstone"},
            {"minecraft:cut_red_sandstone_slab", "minecraft:cut_red_sandstone"},
            {"minecraft:smooth_red_sandstone_slab", "minecraft:smooth_red_sandstone"},
            {"minecraft:granite_slab", "minecraft:granite"},
            {"minecraft:polished_granite_slab", "minecraft:polished_granite"},
            {"minecraft:diorite_slab", "minecraft:diorite"},
            {"minecraft:polished_diorite_slab", "minecraft:polished_diorite"},
            {"minecraft:andesite_slab", "minecraft:andesite"},
            {"minecraft:polished_andesite_slab", "minecraft:polished_andesite"},
            {"minecraft:nether_brick_slab", "minecraft:nether_brick"},
            {"minecraft:red_nether_brick_slab", "minecraft:red_nether_brick"},
            {"minecraft:end_stone_brick_slab", "minecraft:end_bricks"},
            {"minecraft:quartz_slab", "minecraft:quartz_block"},
            {"minecraft:smooth_quartz_slab", "minecraft:smooth_quartz"},
            {"minecraft:purpur_slab", "minecraft:purpur_block"},
            {"minecraft:prismarine_slab", "minecraft:prismarine"},
            {"minecraft:dark_prismarine_slab", "minecraft:dark_prismarine"},
            {"minecraft:prismarine_brick_slab", "minecraft:prismarine_bricks"},
            {"minecraft:crimson_slab", "minecraft:crimson_planks"},
            {"minecraft:warped_slab", "minecraft:warped_planks"},
            {"minecraft:blackstone_slab", "minecraft:blackstone"},
            {"minecraft:polished_blackstone_slab", "minecraft:polished_blackstone"},
            {"minecraft:polished_blackstone_brick_slab", "minecraft:polished_blackstone_bricks"},
            {"minecraft:polished_deepslate_slab", "minecraft:polished_deepslate"},
            {"minecraft:deepslate_tile_slab", "minecraft:deepslate_tiles"},
            {"minecraft:deepslate_brick_slab", "minecraft:deepslate_bricks"},
            {"minecraft:tuff_slab", "minecraft:tuff"},
            {"minecraft:polished_tuff_slab", "minecraft:polished_tuff"},
            {"minecraft:tuff_brick_slab", "minecraft:tuff_bricks"},
            {"minecraft:cinnabar_slab", "minecraft:cinnabar"},
            {"minecraft:polished_cinnabar_slab", "minecraft:polished_cinnabar"},
            {"minecraft:cinnabar_brick_slab", "minecraft:cinnabar_bricks"},
            {"minecraft:sulfur_slab", "minecraft:sulfur"},
            {"minecraft:polished_sulfur_slab", "minecraft:polished_sulfur"},
            {"minecraft:sulfur_brick_slab", "minecraft:sulfur_bricks"},
            {"minecraft:calcite_slab", "minecraft:calcite"},
            {"minecraft:polished_calcite_slab", "minecraft:polished_calcite"},
            {"minecraft:polished_calcite_brick_slab", "minecraft:polished_calcite_bricks"},
            {"minecraft:mud_brick_slab", "minecraft:mud_bricks"},
            {"minecraft:packed_ice_brick_slab", "minecraft:packed_ice_bricks"},
            {"minecraft:snow_brick_slab", "minecraft:snow_bricks"},
            {"minecraft:resin_brick_slab", "minecraft:resin_bricks"},
            {"minecraft:cut_copper_slab", "minecraft:cut_copper"},
            {"minecraft:exposed_cut_copper_slab", "minecraft:exposed_cut_copper"},
            {"minecraft:weathered_cut_copper_slab", "minecraft:weathered_cut_copper"},
            {"minecraft:oxidized_cut_copper_slab", "minecraft:oxidized_cut_copper"},
            {"minecraft:waxed_cut_copper_slab", "minecraft:waxed_cut_copper"},
            {"minecraft:waxed_exposed_cut_copper_slab", "minecraft:waxed_exposed_cut_copper"},
            {"minecraft:waxed_weathered_cut_copper_slab", "minecraft:waxed_weathered_cut_copper"},
            {"minecraft:waxed_oxidized_cut_copper_slab", "minecraft:waxed_oxidized_cut_copper"},
            {"minecraft:light_gray_wool_slab", "minecraft:light_gray_wool"},
            {"minecraft:gray_wool_slab", "minecraft:gray_wool"},
            {"minecraft:black_wool_slab", "minecraft:black_wool"},
            {"minecraft:brown_wool_slab", "minecraft:brown_wool"},
            {"minecraft:orange_wool_slab", "minecraft:orange_wool"},
            {"minecraft:yellow_wool_slab", "minecraft:yellow_wool"},
            {"minecraft:lime_wool_slab", "minecraft:lime_wool"},
            {"minecraft:green_wool_slab", "minecraft:green_wool"},
            {"minecraft:cyan_wool_slab", "minecraft:cyan_wool"},
            {"minecraft:light_blue_wool_slab", "minecraft:light_blue_wool"},
            {"minecraft:purple_wool_slab", "minecraft:purple_wool"},
            {"minecraft:magenta_wool_slab", "minecraft:magenta_wool"},
            {"minecraft:pink_wool_slab", "minecraft:pink_wool"},
            {"minecraft:white_concrete_slab", "minecraft:white_concrete"},
            {"minecraft:light_gray_concrete_slab", "minecraft:light_gray_concrete"},
            {"minecraft:gray_concrete_slab", "minecraft:gray_concrete"},
            {"minecraft:black_concrete_slab", "minecraft:black_concrete"},
            {"minecraft:brown_concrete_slab", "minecraft:brown_concrete"},
            {"minecraft:red_concrete_slab", "minecraft:red_concrete"},
            {"minecraft:orange_concrete_slab", "minecraft:orange_concrete"},
            {"minecraft:yellow_concrete_slab", "minecraft:yellow_concrete"},
            {"minecraft:lime_concrete_slab", "minecraft:lime_concrete"},
            {"minecraft:green_concrete_slab", "minecraft:green_concrete"},
            {"minecraft:cyan_concrete_slab", "minecraft:cyan_concrete"},
            {"minecraft:light_blue_concrete_slab", "minecraft:light_blue_concrete"},
            {"minecraft:blue_concrete_slab", "minecraft:blue_concrete"},
            {"minecraft:purple_concrete_slab", "minecraft:purple_concrete"},
            {"minecraft:magenta_concrete_slab", "minecraft:magenta_concrete"},
            {"minecraft:pink_concrete_slab", "minecraft:pink_concrete"},
            {"minecraft:white_wool_slab", "minecraft:white_wool"},
            {"minecraft:red_wool_slab", "minecraft:red_wool"},
            {"minecraft:blue_wool_slab", "minecraft:blue_wool"},
        };


        // дошки виходять із будь-чого в рядку, а кора з чотирьох колод
        struct Timber {
            const char *planks;
            const char *log, *wood;
            const char *strippedLog, *strippedWood;
        };

        constexpr Timber TIMBER[]{
            {"minecraft:oak_planks", "minecraft:oak_log", "minecraft:oak_wood",
             "minecraft:stripped_oak_log", "minecraft:stripped_oak_wood"},
            {"minecraft:spruce_planks", "minecraft:spruce_log", "minecraft:spruce_wood",
             "minecraft:stripped_spruce_log", "minecraft:stripped_spruce_wood"},
            {"minecraft:birch_planks", "minecraft:birch_log", "minecraft:birch_wood",
             "minecraft:stripped_birch_log", "minecraft:stripped_birch_wood"},
            {"minecraft:jungle_planks", "minecraft:jungle_log", "minecraft:jungle_wood",
             "minecraft:stripped_jungle_log", "minecraft:stripped_jungle_wood"},
            {"minecraft:acacia_planks", "minecraft:acacia_log", "minecraft:acacia_wood",
             "minecraft:stripped_acacia_log", "minecraft:stripped_acacia_wood"},
            {"minecraft:dark_oak_planks", "minecraft:dark_oak_log", "minecraft:dark_oak_wood",
             "minecraft:stripped_dark_oak_log", "minecraft:stripped_dark_oak_wood"},
            {"minecraft:mangrove_planks", "minecraft:mangrove_log", "minecraft:mangrove_wood",
             "minecraft:stripped_mangrove_log", "minecraft:stripped_mangrove_wood"},
            {"minecraft:poplar_planks", "minecraft:poplar_log", "minecraft:poplar_wood",
             "minecraft:stripped_poplar_log", "minecraft:stripped_poplar_wood"},
            {"minecraft:cherry_planks", "minecraft:cherry_log", "minecraft:cherry_wood",
             "minecraft:stripped_cherry_log", "minecraft:stripped_cherry_wood"},
            {"minecraft:pale_oak_planks", "minecraft:pale_oak_log", "minecraft:pale_oak_wood",
             "minecraft:stripped_pale_oak_log", "minecraft:stripped_pale_oak_wood"},
            {"minecraft:crimson_planks", "minecraft:crimson_stem", "minecraft:crimson_hyphae",
             "minecraft:stripped_crimson_stem", "minecraft:stripped_crimson_hyphae"},
            {"minecraft:warped_planks", "minecraft:warped_stem", "minecraft:warped_hyphae",
             "minecraft:stripped_warped_stem", "minecraft:stripped_warped_hyphae"},
        };

        // що збирають із дощок
        struct Joinery {
            const char *planks;
            const char *door, *trapdoor, *fence, *gate;
        };

        constexpr Joinery JOINERY[]{
            {"minecraft:oak_planks", "minecraft:wooden_door", "minecraft:trapdoor", "minecraft:oak_fence", "minecraft:fence_gate"},
            {"minecraft:spruce_planks", "minecraft:spruce_door", "minecraft:spruce_trapdoor", "minecraft:spruce_fence", "minecraft:spruce_fence_gate"},
            {"minecraft:birch_planks", "minecraft:birch_door", "minecraft:birch_trapdoor", "minecraft:birch_fence", "minecraft:birch_fence_gate"},
            {"minecraft:jungle_planks", "minecraft:jungle_door", "minecraft:jungle_trapdoor", "minecraft:jungle_fence", "minecraft:jungle_fence_gate"},
            {"minecraft:acacia_planks", "minecraft:acacia_door", "minecraft:acacia_trapdoor", "minecraft:acacia_fence", "minecraft:acacia_fence_gate"},
            {"minecraft:dark_oak_planks", "minecraft:dark_oak_door", "minecraft:dark_oak_trapdoor", "minecraft:dark_oak_fence", "minecraft:dark_oak_fence_gate"},
            {"minecraft:mangrove_planks", "minecraft:mangrove_door", "minecraft:mangrove_trapdoor", "minecraft:mangrove_fence", "minecraft:mangrove_fence_gate"},
            {"minecraft:poplar_planks", "minecraft:poplar_door", "minecraft:poplar_trapdoor", "minecraft:poplar_fence", "minecraft:poplar_fence_gate"},
            {"minecraft:cherry_planks", "minecraft:cherry_door", "minecraft:cherry_trapdoor", "minecraft:cherry_fence", "minecraft:cherry_fence_gate"},
            {"minecraft:pale_oak_planks", "minecraft:pale_oak_door", "minecraft:pale_oak_trapdoor", "minecraft:pale_oak_fence", "minecraft:pale_oak_fence_gate"},
            {"minecraft:bamboo_planks", "minecraft:bamboo_door", "minecraft:bamboo_trapdoor", "minecraft:bamboo_fence", "minecraft:bamboo_fence_gate"},
            {"minecraft:crimson_planks", "minecraft:crimson_door", "minecraft:crimson_trapdoor", "minecraft:crimson_fence", "minecraft:crimson_fence_gate"},
            {"minecraft:warped_planks", "minecraft:warped_door", "minecraft:warped_trapdoor", "minecraft:warped_fence", "minecraft:warped_fence_gate"},
        };

        // кам'яний забір і блок, з якого його роблять
        struct WallOf {
            const char *wall;
            const char *block;
        };

        constexpr WallOf WALLS[]{
            {"minecraft:cobblestone_wall", "minecraft:cobblestone"},
            {"minecraft:mossy_cobblestone_wall", "minecraft:mossy_cobblestone"},
            {"minecraft:granite_wall", "minecraft:granite"},
            {"minecraft:diorite_wall", "minecraft:diorite"},
            {"minecraft:andesite_wall", "minecraft:andesite"},
            {"minecraft:sandstone_wall", "minecraft:sandstone"},
            {"minecraft:red_sandstone_wall", "minecraft:red_sandstone"},
            {"minecraft:stone_brick_wall", "minecraft:stone_bricks"},
            {"minecraft:mossy_stone_brick_wall", "minecraft:mossy_stone_bricks"},
            {"minecraft:brick_wall", "minecraft:brick_block"},
            {"minecraft:nether_brick_wall", "minecraft:nether_brick"},
            {"minecraft:red_nether_brick_wall", "minecraft:red_nether_brick"},
            {"minecraft:end_stone_brick_wall", "minecraft:end_bricks"},
            {"minecraft:prismarine_wall", "minecraft:prismarine"},
            {"minecraft:blackstone_wall", "minecraft:blackstone"},
            {"minecraft:polished_blackstone_wall", "minecraft:polished_blackstone"},
            {"minecraft:polished_blackstone_brick_wall", "minecraft:polished_blackstone_bricks"},
            {"minecraft:cobbled_deepslate_wall", "minecraft:cobbled_deepslate"},
            {"minecraft:deepslate_tile_wall", "minecraft:deepslate_tiles"},
            {"minecraft:polished_deepslate_wall", "minecraft:polished_deepslate"},
            {"minecraft:deepslate_brick_wall", "minecraft:deepslate_bricks"},
            {"minecraft:tuff_wall", "minecraft:tuff"},
            {"minecraft:tuff_brick_wall", "minecraft:tuff_bricks"},
            {"minecraft:polished_tuff_wall", "minecraft:polished_tuff"},
            {"minecraft:cinnabar_wall", "minecraft:cinnabar"},
            {"minecraft:polished_cinnabar_wall", "minecraft:polished_cinnabar"},
            {"minecraft:cinnabar_brick_wall", "minecraft:cinnabar_bricks"},
            {"minecraft:sulfur_wall", "minecraft:sulfur"},
            {"minecraft:polished_sulfur_wall", "minecraft:polished_sulfur"},
            {"minecraft:sulfur_brick_wall", "minecraft:sulfur_bricks"},
            {"minecraft:calcite_wall", "minecraft:calcite"},
            {"minecraft:polished_calcite_wall", "minecraft:polished_calcite"},
            {"minecraft:polished_calcite_brick_wall", "minecraft:polished_calcite_bricks"},
            {"minecraft:mud_brick_wall", "minecraft:mud_bricks"},
            {"minecraft:packed_ice_brick_wall", "minecraft:packed_ice_bricks"},
            {"minecraft:snow_brick_wall", "minecraft:snow_bricks"},
            {"minecraft:resin_brick_wall", "minecraft:resin_bricks"},
        };

        RecipeBook vanillaRecipes() {
            RecipeBook book;



            book.shaped({"minecraft:glass_pane", 16}, {"GGG", "GGG"}, {{'G', "minecraft:glass"}});
            book.shaped({"minecraft:tinted_glass", 2},
                        {
                            " A ",
                            "AGA",
                            " A "
                        },
                        {{'A', "minecraft:amethyst_shard"}, {'G', "minecraft:glass"}});
            for (const auto& [glass, pane, dye] : STAINED_GLASS) {
                book.shaped({glass, 8}, {"GGG", "GDG", "GGG"}, {{'G', "minecraft:glass"}, {'D', dye}});
                book.shaped({pane, 16}, {"GGG", "GGG"}, {{'G', glass}});
                book.shaped({pane, 8}, {"PPP", "PDP", "PPP"}, {{'P', "minecraft:glass_pane"}, {'D', dye}});
            }


            book.shaped({"minecraft:torch", 4},
            {
                "C",
                "|"
            },
            {{'C', COALS}, {'|', "minecraft:stick"}});
            for (const auto &[slab, block]: SLABS) {
                book.shaped({slab, 6}, {"BBB"}, {{'B', block}});
            }
            for (const auto &[planks, log, wood, strippedLog, strippedWood]: TIMBER) {
                for (const auto *source: {log, wood, strippedLog, strippedWood}) {
                    book.shapeless({planks, 4}, {source});
                }
                book.shaped({wood, 3}, {"LL", "LL"}, {{'L', log}});
                book.shaped({strippedWood, 3}, {"LL", "LL"}, {{'L', strippedLog}});
            }
            book.shapeless({"minecraft:bamboo_planks", 2}, {"minecraft:bamboo_block"});
            book.shapeless({"minecraft:bamboo_planks", 2}, {"minecraft:stripped_bamboo_block"});
            for (const auto &[planks, door, trapdoor, fence, gate]: JOINERY) {
                book.shaped({door, 3}, {"PP", "PP", "PP"}, {{'P', planks}});
                book.shaped({trapdoor, 2}, {"PPP", "PPP"}, {{'P', planks}});
                book.shaped({fence, 3}, {"P|P", "P|P"}, {{'P', planks}, {'|', "minecraft:stick"}});
                book.shaped({gate}, {"|P|", "|P|"}, {{'P', planks}, {'|', "minecraft:stick"}});
            }
            for (const auto &[wall, block]: WALLS) {
                book.shaped({wall, 6}, {"BBB", "BBB"}, {{'B', block}});
            }
            for (const auto &[stairs, block]: STAIRS) {
                book.shaped({stairs, 4},
                            {
                                "B  ",
                                "BB ",
                                "BBB"
                            },
                            {{'B', block}});
            }
            book.smelt({"minecraft:cooked_mutton"}, "minecraft:mutton");
            book.shaped({"minecraft:stick", 4},
                        {
                            "P",
                            "P"
                        },
                        {{'P', PLANKS}});

            book.shaped({"minecraft:crafting_table"},
                        {
                            "PP",
                            "PP"
                        },
                        {{'P', PLANKS}});

            book.shaped({"minecraft:empty_map"},
                        {
                            "PPP",
                            "PPP",
                            "PPP"
                        },
                        {{'P', "minecraft:paper"}});

            book.shaped({"minecraft:frame"},
                        {
                            "|||",
                            "|L|",
                            "|||"
                        },
                        {{'|', "minecraft:stick"}, {'L', "minecraft:leather"}});

            book.shaped({"minecraft:stone_bricks", 4},
                        {
                            "SS",
                            "SS"
                        },
                        {{'S', "minecraft:stone"}});

            for (const auto& [result, count, block] : SQUARES) {
                book.shaped({result, count},
                            {
                                "BB",
                                "BB"
                            },
                            {{'B', block}});
            }
            book.shaped({"minecraft:bamboo_mosaic"},
                        {
                            "S",
                            "S"
                        },
                        {{'S', "minecraft:bamboo_slab"}});
            book.shapeless({"minecraft:andesite", 2}, {"minecraft:diorite", "minecraft:cobblestone"});

            book.shaped({"minecraft:wooden_pickaxe"},
                        {
                            "PPP",
                            " | ",
                            " | "
                        },
                        {{'P', PLANKS}, {'|', "minecraft:stick"}});

            book.shaped({"minecraft:wooden_axe"},
                        {
                            "PP",
                            "P|",
                            " |"
                        },
                        {{'P', PLANKS}, {'|', "minecraft:stick"}});

            book.shaped({"minecraft:wooden_shovel"},
                        {
                            "P",
                            "|",
                            "|"
                        },
                        {{'P', PLANKS}, {'|', "minecraft:stick"}});

            book.shaped({"minecraft:wooden_hoe"},
                        {
                            "PP",
                            " |",
                            " |"
                        },
                        {{'P', PLANKS}, {'|', "minecraft:stick"}});

            book.shaped({"minecraft:stone_pickaxe"},
                        {
                            "SSS",
                            " | ",
                            " | "
                        },
                        {{'S', STONES}, {'|', "minecraft:stick"}});

            book.shaped({"minecraft:stone_axe"},
                        {
                            "SS",
                            "S|",
                            " |"
                        },
                        {{'S', STONES}, {'|', "minecraft:stick"}});

            book.shaped({"minecraft:stone_shovel"},
                        {
                            "S",
                            "|",
                            "|"
                        },
                        {{'S', STONES}, {'|', "minecraft:stick"}});

            book.shaped({"minecraft:stone_hoe"},
                        {
                            "SS",
                            " |",
                            " |"
                        },
                        {{'S', STONES}, {'|', "minecraft:stick"}});

            book.shaped({"minecraft:chest"},
                        {
                            "PPP",
                            "P P",
                            "PPP"
                        },
                        {{'P', PLANKS}});


            book.shaped({"minecraft:furnace"},
                        {
                            "SSS",
                            "S S",
                            "SSS"
                        },
                        {{'S', STONES}});

            book.shaped({"minecraft:brick_block"},
                        {
                            "BB",
                            "BB"
                        },
                        {{'B', "minecraft:brick"}});


            book.shaped({"minecraft:iron_pickaxe"},
                        {
                            "III",
                            " | ",
                            " | "
                        },
                        {{'I', "minecraft:iron_ingot"}, {'|', "minecraft:stick"}});

            book.shaped({"minecraft:iron_axe"},
                        {
                            "II",
                            "I|",
                            " |"
                        },
                        {{'I', "minecraft:iron_ingot"}, {'|', "minecraft:stick"}});

            book.shaped({"minecraft:iron_shovel"},
                        {
                            "I",
                            "|",
                            "|"
                        },
                        {{'I', "minecraft:iron_ingot"}, {'|', "minecraft:stick"}});

            book.shaped({"minecraft:iron_sword"},
                        {
                            "I",
                            "I",
                            "|"
                        },
                        {{'I', "minecraft:iron_ingot"}, {'|', "minecraft:stick"}});

            book.shaped({"minecraft:iron_block"},
                        {
                            "III",
                            "III",
                            "III"
                        },
                        {{'I', "minecraft:iron_ingot"}});


            book.shaped({"minecraft:iron_hoe"},
                        {
                            "II",
                            " |",
                            " |"
                        },
                        {{'I', "minecraft:iron_ingot"}, {'|', "minecraft:stick"}});

            book.shaped({"minecraft:golden_pickaxe"},
                        {
                            "GGG",
                            " | ",
                            " | "
                        },
                        {{'G', "minecraft:gold_ingot"}, {'|', "minecraft:stick"}});

            book.shaped({"minecraft:golden_axe"},
                        {
                            "GG",
                            "G|",
                            " |"
                        },
                        {{'G', "minecraft:gold_ingot"}, {'|', "minecraft:stick"}});

            book.shaped({"minecraft:golden_shovel"},
                        {
                            "G",
                            "|",
                            "|"
                        },
                        {{'G', "minecraft:gold_ingot"}, {'|', "minecraft:stick"}});

            book.shaped({"minecraft:golden_hoe"},
                        {
                            "GG",
                            " |",
                            " |"
                        },
                        {{'G', "minecraft:gold_ingot"}, {'|', "minecraft:stick"}});

            book.shaped({"minecraft:diamond_pickaxe"},
                        {
                            "DDD",
                            " | ",
                            " | "
                        },
                        {{'D', "minecraft:diamond"}, {'|', "minecraft:stick"}});

            book.shaped({"minecraft:diamond_axe"},
                        {
                            "DD",
                            "D|",
                            " |"
                        },
                        {{'D', "minecraft:diamond"}, {'|', "minecraft:stick"}});

            book.shaped({"minecraft:diamond_shovel"},
                        {
                            "D",
                            "|",
                            "|"
                        },
                        {{'D', "minecraft:diamond"}, {'|', "minecraft:stick"}});

            book.shaped({"minecraft:diamond_hoe"},
                        {
                            "DD",
                            " |",
                            " |"
                        },
                        {{'D', "minecraft:diamond"}, {'|', "minecraft:stick"}});
            book.shaped({"minecraft:bucket"},
                        {
                            "I I",
                            " I "
                        },
                        {{'I', "minecraft:iron_ingot"}});
            book.shaped({"minecraft:bread"}, {"WWW"}, {{'W', "minecraft:wheat"}});
            book.shapeless({"minecraft:iron_ingot", 9}, {"minecraft:iron_block"});

            for (const auto& [powder, dye] : POWDERS) {
                book.shapeless({powder, 8}, {dye, "minecraft:sand", "minecraft:sand", "minecraft:sand", "minecraft:sand",
                                             "minecraft:gravel", "minecraft:gravel", "minecraft:gravel", "minecraft:gravel"});
            }

            book.smelt({"minecraft:stone"}, "minecraft:cobblestone");
            book.smelt({"minecraft:smooth_stone"}, "minecraft:stone");
            book.smelt({"minecraft:glass"}, "minecraft:sand");
            book.smelt({"minecraft:smooth_sandstone"}, "minecraft:sandstone");
            book.smelt({"minecraft:smooth_red_sandstone"}, "minecraft:red_sandstone");
            book.smelt({"minecraft:smooth_quartz"}, "minecraft:quartz_block");
            book.smelt({"minecraft:brick"}, "minecraft:clay_ball");
            book.smelt({"minecraft:netherbrick"}, "minecraft:netherrack");
            book.smelt({"minecraft:iron_ingot"}, "minecraft:raw_iron");
            book.smelt({"minecraft:gold_ingot"}, "minecraft:raw_gold");
            book.smelt({"minecraft:charcoal"}, LOGS);

            book.shaped({"minecraft:ender_chest"},
                        {
                            "OOO",
                            "OEO",
                            "OOO"
                        },
                        {{'O', "minecraft:obsidian"}, {'E', "minecraft:ender_eye"}});
            return book;
        }
    } // namespace

    bool Ingredient::accepts(std::int16_t item) const {
        if (isTag) {
            return std::ranges::contains(items().tagged(name), item);
        }
        const auto *wanted = items().find(name);
        return wanted && wanted->id == item;
    }

    void RecipeBook::shapeless(Result result, std::initializer_list<Ingredient> input) {
        add(result, {.input = input});
    }

    void RecipeBook::shaped(Result result, std::initializer_list<std::string_view> rows,
                            std::initializer_list<Key> keys) {
        if (rows.size() == 0) {
            fail(result, "порожній малюнок");
        }
        const auto width = rows.begin()->size();
        std::vector<Ingredient> input;
        for (const auto row: rows) {
            if (row.size() != width) {
                fail(result, "рядки різної довжини");
            }
            for (const char symbol: row) {
                if (symbol == ' ') {
                    input.emplace_back();
                    continue;
                }
                const auto key = std::ranges::find(keys, symbol, &Key::symbol);
                if (key == keys.end()) {
                    fail(result, std::string{"невідома буква "} + symbol);
                }
                input.push_back(key->ingredient);
            }
        }
        add(result, {
                .width = static_cast<int>(width), .height = static_cast<int>(rows.size()), .input = std::move(input)
            });
    }

    void RecipeBook::smelt(Result result, Ingredient input) {
        add(result, {.input = {input}, .station = Station::FURNACE});
        const auto remember = [&](std::int16_t item) {
            if (!smelting_.emplace(item, recipes_.size() - 1).second) {
                fail(result, "цей предмет уже плавиться в щось інше");
            }
        };
        if (!input.isTag) {
            remember(items().find(input.name)->id);
            return;
        }
        for (const auto item: items().tagged(input.name)) {
            remember(item);
        }
    }

    const Recipe *RecipeBook::smelting(std::int16_t item) const {
        const auto it = smelting_.find(item);
        return it == smelting_.end() ? nullptr : &recipes_[it->second];
    }

    const Recipe *RecipeBook::find(std::uint64_t number) const {
        return number == 0 || number > recipes_.size() ? nullptr : &recipes_[number - 1];
    }

    void RecipeBook::add(Result result, Recipe recipe) {
        const auto *output = items().find(result.item);
        if (!output) {
            fail(result, "такого предмета немає");
        }
        for (const auto &ingredient: recipe.input) {
            const bool known = ingredient.isTag
                                   ? !items().tagged(ingredient.name).empty()
                                   : ingredient.empty() || items().find(ingredient.name);
            if (!known) {
                fail(result, "немає складника " + std::string{ingredient.name});
            }
        }
        recipe.output = output->id;
        recipe.count = result.count;
        recipes_.push_back(std::move(recipe));
    }

    const RecipeBook &recipes() {
        static const auto book = vanillaRecipes();
        return book;
    }
} // namespace gc::world
