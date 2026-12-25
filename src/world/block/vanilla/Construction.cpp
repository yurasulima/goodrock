#include "Vanilla.hpp"
#include "world/block/BlockProperties.hpp"

// будівельні блоки
namespace gc::world {
    using namespace properties;

    void addConstruction(BlockRegistry& registry) {
        // planks
        registry.add("minecraft:oak_planks", Mineable{2.f});
        registry.add("minecraft:spruce_planks", Mineable{2.f});
        registry.add("minecraft:birch_planks", Mineable{2.f});
        registry.add("minecraft:jungle_planks", Mineable{2.f});
        registry.add("minecraft:acacia_planks", Mineable{2.f});
        registry.add("minecraft:dark_oak_planks", Mineable{2.f});
        registry.add("minecraft:mangrove_planks", Mineable{2.f});
        registry.add("minecraft:poplar_planks", Mineable{2.f});
        registry.add("minecraft:cherry_planks", Mineable{2.f});
        registry.add("minecraft:pale_oak_planks", Mineable{2.f});
        registry.add("minecraft:bamboo_planks", Mineable{2.f});
        registry.add("minecraft:bamboo_mosaic", Mineable{2.f});
        registry.add("minecraft:crimson_planks", Mineable{2.f});
        registry.add("minecraft:warped_planks", Mineable{2.f});

        // walls
        registry.add("minecraft:cobblestone_wall",
                     {WALL_CONNECTION_TYPE_EAST, WALL_CONNECTION_TYPE_NORTH, WALL_CONNECTION_TYPE_SOUTH,
                      WALL_CONNECTION_TYPE_WEST, WALL_POST_BIT},
                     Mineable{2.f, false});
        registry.add("minecraft:mossy_cobblestone_wall",
                     {WALL_CONNECTION_TYPE_EAST, WALL_CONNECTION_TYPE_NORTH, WALL_CONNECTION_TYPE_SOUTH,
                      WALL_CONNECTION_TYPE_WEST, WALL_POST_BIT},
                     Mineable{2.f, false});
        registry.add("minecraft:granite_wall",
                     {WALL_CONNECTION_TYPE_EAST, WALL_CONNECTION_TYPE_NORTH, WALL_CONNECTION_TYPE_SOUTH,
                      WALL_CONNECTION_TYPE_WEST, WALL_POST_BIT},
                     Mineable{1.5f, false});
        registry.add("minecraft:diorite_wall",
                     {WALL_CONNECTION_TYPE_EAST, WALL_CONNECTION_TYPE_NORTH, WALL_CONNECTION_TYPE_SOUTH,
                      WALL_CONNECTION_TYPE_WEST, WALL_POST_BIT},
                     Mineable{1.5f, false});
        registry.add("minecraft:andesite_wall",
                     {WALL_CONNECTION_TYPE_EAST, WALL_CONNECTION_TYPE_NORTH, WALL_CONNECTION_TYPE_SOUTH,
                      WALL_CONNECTION_TYPE_WEST, WALL_POST_BIT},
                     Mineable{1.5f, false});
        registry.add("minecraft:sandstone_wall",
                     {WALL_CONNECTION_TYPE_EAST, WALL_CONNECTION_TYPE_NORTH, WALL_CONNECTION_TYPE_SOUTH,
                      WALL_CONNECTION_TYPE_WEST, WALL_POST_BIT},
                     Mineable{0.8f, false});
        registry.add("minecraft:red_sandstone_wall",
                     {WALL_CONNECTION_TYPE_EAST, WALL_CONNECTION_TYPE_NORTH, WALL_CONNECTION_TYPE_SOUTH,
                      WALL_CONNECTION_TYPE_WEST, WALL_POST_BIT},
                     Mineable{0.8f, false});
        registry.add("minecraft:stone_brick_wall",
                     {WALL_CONNECTION_TYPE_EAST, WALL_CONNECTION_TYPE_NORTH, WALL_CONNECTION_TYPE_SOUTH,
                      WALL_CONNECTION_TYPE_WEST, WALL_POST_BIT},
                     Mineable{1.5f, false});
        registry.add("minecraft:mossy_stone_brick_wall",
                     {WALL_CONNECTION_TYPE_EAST, WALL_CONNECTION_TYPE_NORTH, WALL_CONNECTION_TYPE_SOUTH,
                      WALL_CONNECTION_TYPE_WEST, WALL_POST_BIT},
                     Mineable{1.5f, false});
        registry.add("minecraft:brick_wall",
                     {WALL_CONNECTION_TYPE_EAST, WALL_CONNECTION_TYPE_NORTH, WALL_CONNECTION_TYPE_SOUTH,
                      WALL_CONNECTION_TYPE_WEST, WALL_POST_BIT},
                     Mineable{2.f, false});
        registry.add("minecraft:nether_brick_wall",
                     {WALL_CONNECTION_TYPE_EAST, WALL_CONNECTION_TYPE_NORTH, WALL_CONNECTION_TYPE_SOUTH,
                      WALL_CONNECTION_TYPE_WEST, WALL_POST_BIT},
                     Mineable{2.f, false});
        registry.add("minecraft:red_nether_brick_wall",
                     {WALL_CONNECTION_TYPE_EAST, WALL_CONNECTION_TYPE_NORTH, WALL_CONNECTION_TYPE_SOUTH,
                      WALL_CONNECTION_TYPE_WEST, WALL_POST_BIT},
                     Mineable{2.f, false});
        registry.add("minecraft:end_stone_brick_wall",
                     {WALL_CONNECTION_TYPE_EAST, WALL_CONNECTION_TYPE_NORTH, WALL_CONNECTION_TYPE_SOUTH,
                      WALL_CONNECTION_TYPE_WEST, WALL_POST_BIT},
                     Mineable{3.f, false});
        registry.add("minecraft:prismarine_wall",
                     {WALL_CONNECTION_TYPE_EAST, WALL_CONNECTION_TYPE_NORTH, WALL_CONNECTION_TYPE_SOUTH,
                      WALL_CONNECTION_TYPE_WEST, WALL_POST_BIT},
                     Mineable{1.5f, false});
        registry.add("minecraft:blackstone_wall",
                     {WALL_CONNECTION_TYPE_EAST, WALL_CONNECTION_TYPE_NORTH, WALL_CONNECTION_TYPE_SOUTH,
                      WALL_CONNECTION_TYPE_WEST, WALL_POST_BIT},
                     Mineable{1.5f, false});
        registry.add("minecraft:polished_blackstone_wall",
                     {WALL_CONNECTION_TYPE_EAST, WALL_CONNECTION_TYPE_NORTH, WALL_CONNECTION_TYPE_SOUTH,
                      WALL_CONNECTION_TYPE_WEST, WALL_POST_BIT},
                     Mineable{2.f, false});
        registry.add("minecraft:polished_blackstone_brick_wall",
                     {WALL_CONNECTION_TYPE_EAST, WALL_CONNECTION_TYPE_NORTH, WALL_CONNECTION_TYPE_SOUTH,
                      WALL_CONNECTION_TYPE_WEST, WALL_POST_BIT},
                     Mineable{1.5f, false});
        registry.add("minecraft:cobbled_deepslate_wall",
                     {WALL_CONNECTION_TYPE_EAST, WALL_CONNECTION_TYPE_NORTH, WALL_CONNECTION_TYPE_SOUTH,
                      WALL_CONNECTION_TYPE_WEST, WALL_POST_BIT},
                     Mineable{3.5f, false});
        registry.add("minecraft:deepslate_tile_wall",
                     {WALL_CONNECTION_TYPE_EAST, WALL_CONNECTION_TYPE_NORTH, WALL_CONNECTION_TYPE_SOUTH,
                      WALL_CONNECTION_TYPE_WEST, WALL_POST_BIT},
                     Mineable{3.5f, false});
        registry.add("minecraft:polished_deepslate_wall",
                     {WALL_CONNECTION_TYPE_EAST, WALL_CONNECTION_TYPE_NORTH, WALL_CONNECTION_TYPE_SOUTH,
                      WALL_CONNECTION_TYPE_WEST, WALL_POST_BIT},
                     Mineable{3.5f, false});
        registry.add("minecraft:deepslate_brick_wall",
                     {WALL_CONNECTION_TYPE_EAST, WALL_CONNECTION_TYPE_NORTH, WALL_CONNECTION_TYPE_SOUTH,
                      WALL_CONNECTION_TYPE_WEST, WALL_POST_BIT},
                     Mineable{3.5f, false});
        registry.add("minecraft:tuff_wall",
                     {WALL_CONNECTION_TYPE_EAST, WALL_CONNECTION_TYPE_NORTH, WALL_CONNECTION_TYPE_SOUTH,
                      WALL_CONNECTION_TYPE_WEST, WALL_POST_BIT},
                     Mineable{1.5f, false});
        registry.add("minecraft:tuff_brick_wall",
                     {WALL_CONNECTION_TYPE_EAST, WALL_CONNECTION_TYPE_NORTH, WALL_CONNECTION_TYPE_SOUTH,
                      WALL_CONNECTION_TYPE_WEST, WALL_POST_BIT},
                     Mineable{1.5f, false});
        registry.add("minecraft:polished_tuff_wall",
                     {WALL_CONNECTION_TYPE_EAST, WALL_CONNECTION_TYPE_NORTH, WALL_CONNECTION_TYPE_SOUTH,
                      WALL_CONNECTION_TYPE_WEST, WALL_POST_BIT},
                     Mineable{1.5f, false});
        registry.add("minecraft:cinnabar_wall",
                     {WALL_CONNECTION_TYPE_EAST, WALL_CONNECTION_TYPE_NORTH, WALL_CONNECTION_TYPE_SOUTH,
                      WALL_CONNECTION_TYPE_WEST, WALL_POST_BIT},
                     Mineable{1.5f, false});
        registry.add("minecraft:polished_cinnabar_wall",
                     {WALL_CONNECTION_TYPE_EAST, WALL_CONNECTION_TYPE_NORTH, WALL_CONNECTION_TYPE_SOUTH,
                      WALL_CONNECTION_TYPE_WEST, WALL_POST_BIT},
                     Mineable{1.5f, false});
        registry.add("minecraft:cinnabar_brick_wall",
                     {WALL_CONNECTION_TYPE_EAST, WALL_CONNECTION_TYPE_NORTH, WALL_CONNECTION_TYPE_SOUTH,
                      WALL_CONNECTION_TYPE_WEST, WALL_POST_BIT},
                     Mineable{1.5f, false});
        registry.add("minecraft:sulfur_wall",
                     {WALL_CONNECTION_TYPE_EAST, WALL_CONNECTION_TYPE_NORTH, WALL_CONNECTION_TYPE_SOUTH,
                      WALL_CONNECTION_TYPE_WEST, WALL_POST_BIT},
                     Mineable{1.5f, false});
        registry.add("minecraft:polished_sulfur_wall",
                     {WALL_CONNECTION_TYPE_EAST, WALL_CONNECTION_TYPE_NORTH, WALL_CONNECTION_TYPE_SOUTH,
                      WALL_CONNECTION_TYPE_WEST, WALL_POST_BIT},
                     Mineable{1.5f, false});
        registry.add("minecraft:sulfur_brick_wall",
                     {WALL_CONNECTION_TYPE_EAST, WALL_CONNECTION_TYPE_NORTH, WALL_CONNECTION_TYPE_SOUTH,
                      WALL_CONNECTION_TYPE_WEST, WALL_POST_BIT},
                     Mineable{1.5f, false});
        registry.add("minecraft:mud_brick_wall",
                     {WALL_CONNECTION_TYPE_EAST, WALL_CONNECTION_TYPE_NORTH, WALL_CONNECTION_TYPE_SOUTH,
                      WALL_CONNECTION_TYPE_WEST, WALL_POST_BIT},
                     Mineable{1.5f, false});
        registry.add("minecraft:resin_brick_wall",
                     {WALL_CONNECTION_TYPE_EAST, WALL_CONNECTION_TYPE_NORTH, WALL_CONNECTION_TYPE_SOUTH,
                      WALL_CONNECTION_TYPE_WEST, WALL_POST_BIT},
                     Mineable{1.5f, false});

        // fence
        registry.add("minecraft:oak_fence", {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST},
                     Mineable{2.f});
        registry.add("minecraft:spruce_fence", {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST},
                     Mineable{2.f});
        registry.add("minecraft:birch_fence", {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST},
                     Mineable{2.f});
        registry.add("minecraft:jungle_fence", {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST},
                     Mineable{2.f});
        registry.add("minecraft:acacia_fence", {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST},
                     Mineable{2.f});
        registry.add("minecraft:dark_oak_fence", {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST},
                     Mineable{2.f});
        registry.add("minecraft:mangrove_fence", {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST},
                     Mineable{2.f});
        registry.add("minecraft:poplar_fence", {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST},
                     Mineable{2.f});
        registry.add("minecraft:cherry_fence", {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST},
                     Mineable{2.f});
        registry.add("minecraft:pale_oak_fence", {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST},
                     Mineable{2.f});
        registry.add("minecraft:bamboo_fence", {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST},
                     Mineable{2.f});
        registry.add("minecraft:nether_brick_fence",
                     {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST}, Mineable{2.f, false});
        registry.add("minecraft:crimson_fence", {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST},
                     Mineable{2.f});
        registry.add("minecraft:warped_fence", {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST},
                     Mineable{2.f});

        // fenceGate
        registry.add("minecraft:fence_gate", {IN_WALL_BIT, CARDINAL_DIRECTION, OPEN_BIT}, Mineable{2.f});
        registry.add("minecraft:spruce_fence_gate", {IN_WALL_BIT, CARDINAL_DIRECTION, OPEN_BIT}, Mineable{2.f});
        registry.add("minecraft:birch_fence_gate", {IN_WALL_BIT, CARDINAL_DIRECTION, OPEN_BIT}, Mineable{2.f});
        registry.add("minecraft:jungle_fence_gate", {IN_WALL_BIT, CARDINAL_DIRECTION, OPEN_BIT}, Mineable{2.f});
        registry.add("minecraft:acacia_fence_gate", {IN_WALL_BIT, CARDINAL_DIRECTION, OPEN_BIT}, Mineable{2.f});
        registry.add("minecraft:dark_oak_fence_gate", {IN_WALL_BIT, CARDINAL_DIRECTION, OPEN_BIT}, Mineable{2.f});
        registry.add("minecraft:mangrove_fence_gate", {IN_WALL_BIT, CARDINAL_DIRECTION, OPEN_BIT}, Mineable{2.f});
        registry.add("minecraft:poplar_fence_gate", {IN_WALL_BIT, CARDINAL_DIRECTION, OPEN_BIT}, Mineable{2.f});
        registry.add("minecraft:cherry_fence_gate", {IN_WALL_BIT, CARDINAL_DIRECTION, OPEN_BIT}, Mineable{2.f});
        registry.add("minecraft:pale_oak_fence_gate", {IN_WALL_BIT, CARDINAL_DIRECTION, OPEN_BIT}, Mineable{2.f});
        registry.add("minecraft:bamboo_fence_gate", {IN_WALL_BIT, CARDINAL_DIRECTION, OPEN_BIT}, Mineable{2.f});
        registry.add("minecraft:crimson_fence_gate", {IN_WALL_BIT, CARDINAL_DIRECTION, OPEN_BIT}, Mineable{2.f});
        registry.add("minecraft:warped_fence_gate", {IN_WALL_BIT, CARDINAL_DIRECTION, OPEN_BIT}, Mineable{2.f});

        // stairs
        registry.add("minecraft:normal_stone_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{1.5f, false});
        registry.add("minecraft:stone_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{2.f, false});
        registry.add("minecraft:mossy_cobblestone_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{2.f, false});
        registry.add("minecraft:oak_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{2.f});
        registry.add("minecraft:spruce_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{2.f});
        registry.add("minecraft:birch_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{2.f});
        registry.add("minecraft:jungle_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{2.f});
        registry.add("minecraft:acacia_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{2.f});
        registry.add("minecraft:dark_oak_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{2.f});
        registry.add("minecraft:mangrove_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{2.f});
        registry.add("minecraft:poplar_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{2.f});
        registry.add("minecraft:cherry_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{2.f});
        registry.add("minecraft:pale_oak_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{2.f});
        registry.add("minecraft:bamboo_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{2.f});
        registry.add("minecraft:bamboo_mosaic_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{2.f});
        registry.add("minecraft:stone_brick_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{1.5f, false});
        registry.add("minecraft:mossy_stone_brick_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{1.5f, false});
        registry.add("minecraft:sandstone_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{0.8f, false});
        registry.add("minecraft:smooth_sandstone_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{2.f, false});
        registry.add("minecraft:red_sandstone_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{0.8f, false});
        registry.add("minecraft:smooth_red_sandstone_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{2.f, false});
        registry.add("minecraft:granite_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{1.5f, false});
        registry.add("minecraft:polished_granite_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{1.5f, false});
        registry.add("minecraft:diorite_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{1.5f, false});
        registry.add("minecraft:polished_diorite_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{1.5f, false});
        registry.add("minecraft:andesite_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{1.5f, false});
        registry.add("minecraft:polished_andesite_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{1.5f, false});
        registry.add("minecraft:brick_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{2.f, false});
        registry.add("minecraft:nether_brick_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{2.f, false});
        registry.add("minecraft:red_nether_brick_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{2.f, false});
        registry.add("minecraft:end_brick_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{3.f, false});
        registry.add("minecraft:quartz_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{0.8f, false});
        registry.add("minecraft:smooth_quartz_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{2.f, false});
        registry.add("minecraft:purpur_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{1.5f, false});
        registry.add("minecraft:prismarine_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{1.5f, false});
        registry.add("minecraft:dark_prismarine_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{1.5f, false});
        registry.add("minecraft:prismarine_bricks_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{1.5f, false});
        registry.add("minecraft:crimson_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{2.f});
        registry.add("minecraft:warped_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{2.f});
        registry.add("minecraft:blackstone_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{1.5f, false});
        registry.add("minecraft:polished_blackstone_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{2.f, false});
        registry.add("minecraft:polished_blackstone_brick_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{1.5f, false});
        registry.add("minecraft:cobbled_deepslate_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{3.5f, false});
        registry.add("minecraft:deepslate_tile_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{3.5f, false});
        registry.add("minecraft:polished_deepslate_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{3.5f, false});
        registry.add("minecraft:deepslate_brick_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{3.5f, false});
        registry.add("minecraft:tuff_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{1.5f, false});
        registry.add("minecraft:polished_tuff_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{1.5f, false});
        registry.add("minecraft:tuff_brick_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{1.5f, false});
        registry.add("minecraft:cinnabar_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{1.5f, false});
        registry.add("minecraft:polished_cinnabar_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{1.5f, false});
        registry.add("minecraft:cinnabar_brick_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{1.5f, false});
        registry.add("minecraft:sulfur_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{1.5f, false});
        registry.add("minecraft:polished_sulfur_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{1.5f, false});
        registry.add("minecraft:sulfur_brick_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{1.5f, false});
        registry.add("minecraft:mud_brick_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{1.5f, false});
        registry.add("minecraft:resin_brick_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{1.5f, false});
        registry.add("minecraft:cut_copper_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{3.f, false});
        registry.add("minecraft:exposed_cut_copper_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{3.f, false});
        registry.add("minecraft:weathered_cut_copper_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{3.f, false});
        registry.add("minecraft:oxidized_cut_copper_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{3.f, false});
        registry.add("minecraft:waxed_cut_copper_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{3.f, false});
        registry.add("minecraft:waxed_exposed_cut_copper_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{3.f, false});
        registry.add("minecraft:waxed_weathered_cut_copper_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{3.f, false});
        registry.add("minecraft:waxed_oxidized_cut_copper_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{3.f, false});
        registry.add("minecraft:white_wool_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{0.8f});
        registry.add("minecraft:light_gray_wool_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{0.8f});
        registry.add("minecraft:gray_wool_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{0.8f});
        registry.add("minecraft:black_wool_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{0.8f});
        registry.add("minecraft:brown_wool_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{0.8f});
        registry.add("minecraft:red_wool_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{0.8f});
        registry.add("minecraft:orange_wool_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{0.8f});
        registry.add("minecraft:yellow_wool_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{0.8f});
        registry.add("minecraft:lime_wool_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{0.8f});
        registry.add("minecraft:green_wool_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{0.8f});
        registry.add("minecraft:cyan_wool_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{0.8f});
        registry.add("minecraft:light_blue_wool_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{0.8f});
        registry.add("minecraft:blue_wool_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{0.8f});
        registry.add("minecraft:purple_wool_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{0.8f});
        registry.add("minecraft:magenta_wool_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{0.8f});
        registry.add("minecraft:pink_wool_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION}, Mineable{0.8f});
        registry.add("minecraft:white_concrete_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{1.8f, false});
        registry.add("minecraft:light_gray_concrete_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{1.8f, false});
        registry.add("minecraft:gray_concrete_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{1.8f, false});
        registry.add("minecraft:black_concrete_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{1.8f, false});
        registry.add("minecraft:brown_concrete_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{1.8f, false});
        registry.add("minecraft:red_concrete_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{1.8f, false});
        registry.add("minecraft:orange_concrete_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{1.8f, false});
        registry.add("minecraft:yellow_concrete_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{1.8f, false});
        registry.add("minecraft:lime_concrete_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{1.8f, false});
        registry.add("minecraft:green_concrete_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{1.8f, false});
        registry.add("minecraft:cyan_concrete_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{1.8f, false});
        registry.add("minecraft:light_blue_concrete_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{1.8f, false});
        registry.add("minecraft:blue_concrete_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{1.8f, false});
        registry.add("minecraft:purple_concrete_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{1.8f, false});
        registry.add("minecraft:magenta_concrete_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{1.8f, false});
        registry.add("minecraft:pink_concrete_stairs", {CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION},
                     Mineable{1.8f, false});

        // door
        registry.add("minecraft:wooden_door", {DOOR_HINGE_BIT, CARDINAL_DIRECTION, OPEN_BIT, UPPER_BLOCK_BIT},
                     Mineable{3.f});
        registry.add("minecraft:spruce_door", {DOOR_HINGE_BIT, CARDINAL_DIRECTION, OPEN_BIT, UPPER_BLOCK_BIT},
                     Mineable{3.f});
        registry.add("minecraft:birch_door", {DOOR_HINGE_BIT, CARDINAL_DIRECTION, OPEN_BIT, UPPER_BLOCK_BIT},
                     Mineable{3.f});
        registry.add("minecraft:jungle_door", {DOOR_HINGE_BIT, CARDINAL_DIRECTION, OPEN_BIT, UPPER_BLOCK_BIT},
                     Mineable{3.f});
        registry.add("minecraft:acacia_door", {DOOR_HINGE_BIT, CARDINAL_DIRECTION, OPEN_BIT, UPPER_BLOCK_BIT},
                     Mineable{3.f});
        registry.add("minecraft:dark_oak_door", {DOOR_HINGE_BIT, CARDINAL_DIRECTION, OPEN_BIT, UPPER_BLOCK_BIT},
                     Mineable{3.f});
        registry.add("minecraft:mangrove_door", {DOOR_HINGE_BIT, CARDINAL_DIRECTION, OPEN_BIT, UPPER_BLOCK_BIT},
                     Mineable{3.f});
        registry.add("minecraft:poplar_door", {DOOR_HINGE_BIT, CARDINAL_DIRECTION, OPEN_BIT, UPPER_BLOCK_BIT},
                     Mineable{3.f});
        registry.add("minecraft:cherry_door", {DOOR_HINGE_BIT, CARDINAL_DIRECTION, OPEN_BIT, UPPER_BLOCK_BIT},
                     Mineable{3.f});
        registry.add("minecraft:pale_oak_door", {DOOR_HINGE_BIT, CARDINAL_DIRECTION, OPEN_BIT, UPPER_BLOCK_BIT},
                     Mineable{3.f});
        registry.add("minecraft:bamboo_door", {DOOR_HINGE_BIT, CARDINAL_DIRECTION, OPEN_BIT, UPPER_BLOCK_BIT},
                     Mineable{3.f});
        registry.add("minecraft:iron_door", {DOOR_HINGE_BIT, CARDINAL_DIRECTION, OPEN_BIT, UPPER_BLOCK_BIT},
                     Mineable{5.f});
        registry.add("minecraft:crimson_door", {DOOR_HINGE_BIT, CARDINAL_DIRECTION, OPEN_BIT, UPPER_BLOCK_BIT},
                     Mineable{3.f});
        registry.add("minecraft:warped_door", {DOOR_HINGE_BIT, CARDINAL_DIRECTION, OPEN_BIT, UPPER_BLOCK_BIT},
                     Mineable{3.f});
        registry.add("minecraft:copper_door", {DOOR_HINGE_BIT, CARDINAL_DIRECTION, OPEN_BIT, UPPER_BLOCK_BIT},
                     Mineable{3.f});
        registry.add("minecraft:exposed_copper_door", {DOOR_HINGE_BIT, CARDINAL_DIRECTION, OPEN_BIT, UPPER_BLOCK_BIT},
                     Mineable{3.f});
        registry.add("minecraft:weathered_copper_door", {DOOR_HINGE_BIT, CARDINAL_DIRECTION, OPEN_BIT, UPPER_BLOCK_BIT},
                     Mineable{3.f});
        registry.add("minecraft:oxidized_copper_door", {DOOR_HINGE_BIT, CARDINAL_DIRECTION, OPEN_BIT, UPPER_BLOCK_BIT},
                     Mineable{3.f});
        registry.add("minecraft:waxed_copper_door", {DOOR_HINGE_BIT, CARDINAL_DIRECTION, OPEN_BIT, UPPER_BLOCK_BIT},
                     Mineable{3.f});
        registry.add("minecraft:waxed_exposed_copper_door",
                     {DOOR_HINGE_BIT, CARDINAL_DIRECTION, OPEN_BIT, UPPER_BLOCK_BIT}, Mineable{3.f});
        registry.add("minecraft:waxed_weathered_copper_door",
                     {DOOR_HINGE_BIT, CARDINAL_DIRECTION, OPEN_BIT, UPPER_BLOCK_BIT}, Mineable{3.f});
        registry.add("minecraft:waxed_oxidized_copper_door",
                     {DOOR_HINGE_BIT, CARDINAL_DIRECTION, OPEN_BIT, UPPER_BLOCK_BIT}, Mineable{3.f});

        // trapdoor
        registry.add("minecraft:trapdoor", {DIRECTION_3, OPEN_BIT, UPSIDE_DOWN_BIT}, Mineable{3.f});
        registry.add("minecraft:spruce_trapdoor", {DIRECTION_3, OPEN_BIT, UPSIDE_DOWN_BIT}, Mineable{3.f});
        registry.add("minecraft:birch_trapdoor", {DIRECTION_3, OPEN_BIT, UPSIDE_DOWN_BIT}, Mineable{3.f});
        registry.add("minecraft:jungle_trapdoor", {DIRECTION_3, OPEN_BIT, UPSIDE_DOWN_BIT}, Mineable{3.f});
        registry.add("minecraft:acacia_trapdoor", {DIRECTION_3, OPEN_BIT, UPSIDE_DOWN_BIT}, Mineable{3.f});
        registry.add("minecraft:dark_oak_trapdoor", {DIRECTION_3, OPEN_BIT, UPSIDE_DOWN_BIT}, Mineable{3.f});
        registry.add("minecraft:mangrove_trapdoor", {DIRECTION_3, OPEN_BIT, UPSIDE_DOWN_BIT}, Mineable{3.f});
        registry.add("minecraft:poplar_trapdoor", {DIRECTION_3, OPEN_BIT, UPSIDE_DOWN_BIT}, Mineable{3.f});
        registry.add("minecraft:cherry_trapdoor", {DIRECTION_3, OPEN_BIT, UPSIDE_DOWN_BIT}, Mineable{3.f});
        registry.add("minecraft:pale_oak_trapdoor", {DIRECTION_3, OPEN_BIT, UPSIDE_DOWN_BIT}, Mineable{3.f});
        registry.add("minecraft:bamboo_trapdoor", {DIRECTION_3, OPEN_BIT, UPSIDE_DOWN_BIT}, Mineable{3.f});
        registry.add("minecraft:iron_trapdoor", {DIRECTION_3, OPEN_BIT, UPSIDE_DOWN_BIT}, Mineable{5.f, false});
        registry.add("minecraft:crimson_trapdoor", {DIRECTION_3, OPEN_BIT, UPSIDE_DOWN_BIT}, Mineable{3.f});
        registry.add("minecraft:warped_trapdoor", {DIRECTION_3, OPEN_BIT, UPSIDE_DOWN_BIT}, Mineable{3.f});
        registry.add("minecraft:copper_trapdoor", {DIRECTION_3, OPEN_BIT, UPSIDE_DOWN_BIT}, Mineable{3.f, false});
        registry.add("minecraft:exposed_copper_trapdoor", {DIRECTION_3, OPEN_BIT, UPSIDE_DOWN_BIT},
                     Mineable{3.f, false});
        registry.add("minecraft:weathered_copper_trapdoor", {DIRECTION_3, OPEN_BIT, UPSIDE_DOWN_BIT},
                     Mineable{3.f, false});
        registry.add("minecraft:oxidized_copper_trapdoor", {DIRECTION_3, OPEN_BIT, UPSIDE_DOWN_BIT},
                     Mineable{3.f, false});
        registry.add("minecraft:waxed_copper_trapdoor", {DIRECTION_3, OPEN_BIT, UPSIDE_DOWN_BIT}, Mineable{3.f, false});
        registry.add("minecraft:waxed_exposed_copper_trapdoor", {DIRECTION_3, OPEN_BIT, UPSIDE_DOWN_BIT},
                     Mineable{3.f, false});
        registry.add("minecraft:waxed_weathered_copper_trapdoor", {DIRECTION_3, OPEN_BIT, UPSIDE_DOWN_BIT},
                     Mineable{3.f, false});
        registry.add("minecraft:waxed_oxidized_copper_trapdoor", {DIRECTION_3, OPEN_BIT, UPSIDE_DOWN_BIT},
                     Mineable{3.f, false});

        // bars
        registry.add("minecraft:iron_bars", {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST},
                     Mineable{5.f, false});
        registry.add("minecraft:copper_bars", {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST},
                     Mineable{5.f, false});
        registry.add("minecraft:exposed_copper_bars",
                     {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST}, Mineable{5.f, false});
        registry.add("minecraft:weathered_copper_bars",
                     {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST}, Mineable{5.f, false});
        registry.add("minecraft:oxidized_copper_bars",
                     {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST}, Mineable{5.f, false});
        registry.add("minecraft:waxed_copper_bars",
                     {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST}, Mineable{5.f, false});
        registry.add("minecraft:waxed_exposed_copper_bars",
                     {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST}, Mineable{5.f, false});
        registry.add("minecraft:waxed_weathered_copper_bars",
                     {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST}, Mineable{5.f, false});
        registry.add("minecraft:waxed_oxidized_copper_bars",
                     {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST}, Mineable{5.f, false});

        // glass
        registry.add("minecraft:glass", Mineable{0.3f}, Loot{});
        registry.add("minecraft:white_stained_glass", Mineable{0.3f}, Loot{});
        registry.add("minecraft:light_gray_stained_glass", Mineable{0.3f}, Loot{});
        registry.add("minecraft:gray_stained_glass", Mineable{0.3f}, Loot{});
        registry.add("minecraft:black_stained_glass", Mineable{0.3f}, Loot{});
        registry.add("minecraft:brown_stained_glass", Mineable{0.3f}, Loot{});
        registry.add("minecraft:red_stained_glass", Mineable{0.3f}, Loot{});
        registry.add("minecraft:orange_stained_glass", Mineable{0.3f}, Loot{});
        registry.add("minecraft:yellow_stained_glass", Mineable{0.3f}, Loot{});
        registry.add("minecraft:lime_stained_glass", Mineable{0.3f}, Loot{});
        registry.add("minecraft:green_stained_glass", Mineable{0.3f}, Loot{});
        registry.add("minecraft:cyan_stained_glass", Mineable{0.3f}, Loot{});
        registry.add("minecraft:light_blue_stained_glass", Mineable{0.3f}, Loot{});
        registry.add("minecraft:blue_stained_glass", Mineable{0.3f}, Loot{});
        registry.add("minecraft:purple_stained_glass", Mineable{0.3f}, Loot{});
        registry.add("minecraft:magenta_stained_glass", Mineable{0.3f}, Loot{});
        registry.add("minecraft:pink_stained_glass", Mineable{0.3f}, Loot{});
        registry.add("minecraft:tinted_glass", Mineable{0.3f});

        // glassPane
        registry.add("minecraft:glass_pane", {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST},
                     Mineable{0.3f}, Loot{});
        registry.add("minecraft:white_stained_glass_pane",
                     {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST}, Mineable{0.3f}, Loot{});
        registry.add("minecraft:light_gray_stained_glass_pane",
                     {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST}, Mineable{0.3f}, Loot{});
        registry.add("minecraft:gray_stained_glass_pane",
                     {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST}, Mineable{0.3f}, Loot{});
        registry.add("minecraft:black_stained_glass_pane",
                     {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST}, Mineable{0.3f}, Loot{});
        registry.add("minecraft:brown_stained_glass_pane",
                     {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST}, Mineable{0.3f}, Loot{});
        registry.add("minecraft:red_stained_glass_pane",
                     {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST}, Mineable{0.3f}, Loot{});
        registry.add("minecraft:orange_stained_glass_pane",
                     {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST}, Mineable{0.3f}, Loot{});
        registry.add("minecraft:yellow_stained_glass_pane",
                     {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST}, Mineable{0.3f}, Loot{});
        registry.add("minecraft:lime_stained_glass_pane",
                     {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST}, Mineable{0.3f}, Loot{});
        registry.add("minecraft:green_stained_glass_pane",
                     {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST}, Mineable{0.3f}, Loot{});
        registry.add("minecraft:cyan_stained_glass_pane",
                     {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST}, Mineable{0.3f}, Loot{});
        registry.add("minecraft:light_blue_stained_glass_pane",
                     {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST}, Mineable{0.3f}, Loot{});
        registry.add("minecraft:blue_stained_glass_pane",
                     {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST}, Mineable{0.3f}, Loot{});
        registry.add("minecraft:purple_stained_glass_pane",
                     {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST}, Mineable{0.3f}, Loot{});
        registry.add("minecraft:magenta_stained_glass_pane",
                     {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST}, Mineable{0.3f}, Loot{});
        registry.add("minecraft:pink_stained_glass_pane",
                     {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST}, Mineable{0.3f}, Loot{});

        registry.add("minecraft:ladder", {FACING_DIRECTION}, Mineable{0.4f}, Collision{false});
        registry.add("minecraft:scaffolding", {STABILITY, STABILITY_CHECK}, Mineable{0.f}, Collision{false});
        registry.add("minecraft:brick_block", Mineable{2.f, false});

        // slab
        registry.add("minecraft:smooth_stone_slab", {VERTICAL_HALF}, Mineable{2.f, false});
        registry.add("minecraft:normal_stone_slab", {VERTICAL_HALF}, Mineable{2.f, false});
        registry.add("minecraft:cobblestone_slab", {VERTICAL_HALF}, Mineable{2.f, false});
        registry.add("minecraft:mossy_cobblestone_slab", {VERTICAL_HALF}, Mineable{2.f, false});
        registry.add("minecraft:oak_slab", {VERTICAL_HALF}, Mineable{2.f});
        registry.add("minecraft:spruce_slab", {VERTICAL_HALF}, Mineable{2.f});
        registry.add("minecraft:birch_slab", {VERTICAL_HALF}, Mineable{2.f});
        registry.add("minecraft:jungle_slab", {VERTICAL_HALF}, Mineable{2.f});
        registry.add("minecraft:acacia_slab", {VERTICAL_HALF}, Mineable{2.f});
        registry.add("minecraft:dark_oak_slab", {VERTICAL_HALF}, Mineable{2.f});
        registry.add("minecraft:mangrove_slab", {VERTICAL_HALF}, Mineable{2.f});
        registry.add("minecraft:poplar_slab", {VERTICAL_HALF}, Mineable{2.f});
        registry.add("minecraft:cherry_slab", {VERTICAL_HALF}, Mineable{2.f});
        registry.add("minecraft:pale_oak_slab", {VERTICAL_HALF}, Mineable{2.f});
        registry.add("minecraft:bamboo_slab", {VERTICAL_HALF}, Mineable{2.f});
        registry.add("minecraft:bamboo_mosaic_slab", {VERTICAL_HALF}, Mineable{2.f});
        registry.add("minecraft:stone_brick_slab", {VERTICAL_HALF}, Mineable{2.f, false});
        registry.add("minecraft:mossy_stone_brick_slab", {VERTICAL_HALF}, Mineable{1.5f, false});
        registry.add("minecraft:sandstone_slab", {VERTICAL_HALF}, Mineable{2.f, false});
        registry.add("minecraft:cut_sandstone_slab", {VERTICAL_HALF}, Mineable{2.f, false});
        registry.add("minecraft:smooth_sandstone_slab", {VERTICAL_HALF}, Mineable{2.f, false});
        registry.add("minecraft:red_sandstone_slab", {VERTICAL_HALF}, Mineable{2.f, false});
        registry.add("minecraft:cut_red_sandstone_slab", {VERTICAL_HALF}, Mineable{2.f, false});
        registry.add("minecraft:smooth_red_sandstone_slab", {VERTICAL_HALF}, Mineable{2.f, false});
        registry.add("minecraft:granite_slab", {VERTICAL_HALF}, Mineable{1.5f, false});
        registry.add("minecraft:polished_granite_slab", {VERTICAL_HALF}, Mineable{1.5f, false});
        registry.add("minecraft:diorite_slab", {VERTICAL_HALF}, Mineable{1.5f, false});
        registry.add("minecraft:polished_diorite_slab", {VERTICAL_HALF}, Mineable{1.5f, false});
        registry.add("minecraft:andesite_slab", {VERTICAL_HALF}, Mineable{1.5f, false});
        registry.add("minecraft:polished_andesite_slab", {VERTICAL_HALF}, Mineable{1.5f, false});
        registry.add("minecraft:brick_slab", {VERTICAL_HALF}, Mineable{2.f, false});
        registry.add("minecraft:nether_brick_slab", {VERTICAL_HALF}, Mineable{2.f, false});
        registry.add("minecraft:red_nether_brick_slab", {VERTICAL_HALF}, Mineable{2.f, false});
        registry.add("minecraft:end_stone_brick_slab", {VERTICAL_HALF}, Mineable{3.f, false});
        registry.add("minecraft:quartz_slab", {VERTICAL_HALF}, Mineable{2.f, false});
        registry.add("minecraft:smooth_quartz_slab", {VERTICAL_HALF}, Mineable{2.f, false});
        registry.add("minecraft:purpur_slab", {VERTICAL_HALF}, Mineable{2.f, false});
        registry.add("minecraft:prismarine_slab", {VERTICAL_HALF}, Mineable{1.5f, false});
        registry.add("minecraft:dark_prismarine_slab", {VERTICAL_HALF}, Mineable{1.5f, false});
        registry.add("minecraft:prismarine_brick_slab", {VERTICAL_HALF}, Mineable{1.5f, false});
        registry.add("minecraft:crimson_slab", {VERTICAL_HALF}, Mineable{2.f});
        registry.add("minecraft:warped_slab", {VERTICAL_HALF}, Mineable{2.f});
        registry.add("minecraft:blackstone_slab", {VERTICAL_HALF}, Mineable{2.f, false});
        registry.add("minecraft:polished_blackstone_slab", {VERTICAL_HALF}, Mineable{2.f, false});
        registry.add("minecraft:polished_blackstone_brick_slab", {VERTICAL_HALF}, Mineable{2.f, false});
        registry.add("minecraft:cobbled_deepslate_slab", {VERTICAL_HALF}, Mineable{3.5f, false});
        registry.add("minecraft:polished_deepslate_slab", {VERTICAL_HALF}, Mineable{3.5f, false});
        registry.add("minecraft:deepslate_tile_slab", {VERTICAL_HALF}, Mineable{3.5f, false});
        registry.add("minecraft:deepslate_brick_slab", {VERTICAL_HALF}, Mineable{3.5f, false});
        registry.add("minecraft:tuff_slab", {VERTICAL_HALF}, Mineable{1.5f, false});
        registry.add("minecraft:polished_tuff_slab", {VERTICAL_HALF}, Mineable{1.5f, false});
        registry.add("minecraft:tuff_brick_slab", {VERTICAL_HALF}, Mineable{1.5f, false});
        registry.add("minecraft:cinnabar_slab", {VERTICAL_HALF}, Mineable{1.5f, false});
        registry.add("minecraft:polished_cinnabar_slab", {VERTICAL_HALF}, Mineable{1.5f, false});
        registry.add("minecraft:cinnabar_brick_slab", {VERTICAL_HALF}, Mineable{1.5f, false});
        registry.add("minecraft:sulfur_slab", {VERTICAL_HALF}, Mineable{1.5f, false});
        registry.add("minecraft:polished_sulfur_slab", {VERTICAL_HALF}, Mineable{1.5f, false});
        registry.add("minecraft:sulfur_brick_slab", {VERTICAL_HALF}, Mineable{1.5f, false});
        registry.add("minecraft:mud_brick_slab", {VERTICAL_HALF}, Mineable{1.5f, false});
        registry.add("minecraft:resin_brick_slab", {VERTICAL_HALF}, Mineable{1.5f, false});
        registry.add("minecraft:cut_copper_slab", {VERTICAL_HALF}, Mineable{3.f, false});
        registry.add("minecraft:exposed_cut_copper_slab", {VERTICAL_HALF}, Mineable{3.f, false});
        registry.add("minecraft:weathered_cut_copper_slab", {VERTICAL_HALF}, Mineable{3.f, false});
        registry.add("minecraft:oxidized_cut_copper_slab", {VERTICAL_HALF}, Mineable{3.f, false});
        registry.add("minecraft:waxed_cut_copper_slab", {VERTICAL_HALF}, Mineable{3.f, false});
        registry.add("minecraft:waxed_exposed_cut_copper_slab", {VERTICAL_HALF}, Mineable{3.f, false});
        registry.add("minecraft:waxed_weathered_cut_copper_slab", {VERTICAL_HALF}, Mineable{3.f, false});
        registry.add("minecraft:waxed_oxidized_cut_copper_slab", {VERTICAL_HALF}, Mineable{3.f, false});
        registry.add("minecraft:white_wool_slab", {VERTICAL_HALF}, Mineable{0.8f});
        registry.add("minecraft:light_gray_wool_slab", {VERTICAL_HALF}, Mineable{0.8f});
        registry.add("minecraft:gray_wool_slab", {VERTICAL_HALF}, Mineable{0.8f});
        registry.add("minecraft:black_wool_slab", {VERTICAL_HALF}, Mineable{0.8f});
        registry.add("minecraft:brown_wool_slab", {VERTICAL_HALF}, Mineable{0.8f});
        registry.add("minecraft:red_wool_slab", {VERTICAL_HALF}, Mineable{0.8f});
        registry.add("minecraft:orange_wool_slab", {VERTICAL_HALF}, Mineable{0.8f});
        registry.add("minecraft:yellow_wool_slab", {VERTICAL_HALF}, Mineable{0.8f});
        registry.add("minecraft:lime_wool_slab", {VERTICAL_HALF}, Mineable{0.8f});
        registry.add("minecraft:green_wool_slab", {VERTICAL_HALF}, Mineable{0.8f});
        registry.add("minecraft:cyan_wool_slab", {VERTICAL_HALF}, Mineable{0.8f});
        registry.add("minecraft:light_blue_wool_slab", {VERTICAL_HALF}, Mineable{0.8f});
        registry.add("minecraft:blue_wool_slab", {VERTICAL_HALF}, Mineable{0.8f});
        registry.add("minecraft:purple_wool_slab", {VERTICAL_HALF}, Mineable{0.8f});
        registry.add("minecraft:magenta_wool_slab", {VERTICAL_HALF}, Mineable{0.8f});
        registry.add("minecraft:pink_wool_slab", {VERTICAL_HALF}, Mineable{0.8f});
        registry.add("minecraft:white_concrete_slab", {VERTICAL_HALF}, Mineable{1.8f, false});
        registry.add("minecraft:light_gray_concrete_slab", {VERTICAL_HALF}, Mineable{1.8f, false});
        registry.add("minecraft:gray_concrete_slab", {VERTICAL_HALF}, Mineable{1.8f, false});
        registry.add("minecraft:black_concrete_slab", {VERTICAL_HALF}, Mineable{1.8f, false});
        registry.add("minecraft:brown_concrete_slab", {VERTICAL_HALF}, Mineable{1.8f, false});
        registry.add("minecraft:red_concrete_slab", {VERTICAL_HALF}, Mineable{1.8f, false});
        registry.add("minecraft:orange_concrete_slab", {VERTICAL_HALF}, Mineable{1.8f, false});
        registry.add("minecraft:yellow_concrete_slab", {VERTICAL_HALF}, Mineable{1.8f, false});
        registry.add("minecraft:lime_concrete_slab", {VERTICAL_HALF}, Mineable{1.8f, false});
        registry.add("minecraft:green_concrete_slab", {VERTICAL_HALF}, Mineable{1.8f, false});
        registry.add("minecraft:cyan_concrete_slab", {VERTICAL_HALF}, Mineable{1.8f, false});
        registry.add("minecraft:light_blue_concrete_slab", {VERTICAL_HALF}, Mineable{1.8f, false});
        registry.add("minecraft:blue_concrete_slab", {VERTICAL_HALF}, Mineable{1.8f, false});
        registry.add("minecraft:purple_concrete_slab", {VERTICAL_HALF}, Mineable{1.8f, false});
        registry.add("minecraft:magenta_concrete_slab", {VERTICAL_HALF}, Mineable{1.8f, false});
        registry.add("minecraft:pink_concrete_slab", {VERTICAL_HALF}, Mineable{1.8f, false});

        // stoneBrick
        registry.add("minecraft:stone_bricks", Mineable{1.5f, false});
        registry.add("minecraft:mossy_stone_bricks", Mineable{1.5f, false});
        registry.add("minecraft:cracked_stone_bricks", Mineable{1.5f, false});
        registry.add("minecraft:chiseled_stone_bricks", Mineable{1.5f, false});
        registry.add("minecraft:smooth_stone", Mineable{2.f, false});
        registry.add("minecraft:end_bricks", Mineable{3.f, false});
        registry.add("minecraft:polished_blackstone_bricks", Mineable{1.5f, false});
        registry.add("minecraft:cracked_polished_blackstone_bricks", Mineable{1.5f, false});
        registry.add("minecraft:gilded_blackstone", Mineable{1.5f, false});
        registry.add("minecraft:chiseled_polished_blackstone", Mineable{1.5f, false});
        registry.add("minecraft:deepslate_tiles", Mineable{3.5f, false});
        registry.add("minecraft:cracked_deepslate_tiles", Mineable{3.5f, false});
        registry.add("minecraft:deepslate_bricks", Mineable{3.5f, false});
        registry.add("minecraft:tuff_bricks", Mineable{1.5f, false});
        registry.add("minecraft:cracked_deepslate_bricks", Mineable{3.5f, false});
        registry.add("minecraft:chiseled_deepslate", Mineable{3.5f, false});
        registry.add("minecraft:chiseled_tuff", Mineable{1.5f, false});
        registry.add("minecraft:chiseled_tuff_bricks", Mineable{1.5f, false});
        registry.add("minecraft:cinnabar_bricks", Mineable{1.5f, false});
        registry.add("minecraft:chiseled_cinnabar", Mineable{1.5f, false});
        registry.add("minecraft:sulfur_bricks", Mineable{1.5f, false});
        registry.add("minecraft:chiseled_sulfur", Mineable{1.5f, false});

        registry.add("minecraft:cobblestone", Mineable{2.f, false});
        registry.add("minecraft:mossy_cobblestone", Mineable{2.f, false});
        registry.add("minecraft:cobbled_deepslate", Mineable{3.5f, false});

        // sandstone
        registry.add("minecraft:sandstone", Mineable{0.8f, false});
        registry.add("minecraft:chiseled_sandstone", Mineable{0.8f, false});
        registry.add("minecraft:cut_sandstone", Mineable{0.8f, false});
        registry.add("minecraft:smooth_sandstone", Mineable{2.f, false});
        registry.add("minecraft:red_sandstone", Mineable{0.8f, false});
        registry.add("minecraft:chiseled_red_sandstone", Mineable{0.8f, false});
        registry.add("minecraft:cut_red_sandstone", Mineable{0.8f, false});
        registry.add("minecraft:smooth_red_sandstone", Mineable{2.f, false});

        registry.add("minecraft:coal_block", Mineable{5.f, false});
        registry.add("minecraft:dried_kelp_block", Mineable{0.5f});

        // copper
        registry.add("minecraft:copper_block", Mineable{3.f, false});
        registry.add("minecraft:exposed_copper", Mineable{3.f, false});
        registry.add("minecraft:weathered_copper", Mineable{3.f, false});
        registry.add("minecraft:oxidized_copper", Mineable{3.f, false});
        registry.add("minecraft:waxed_copper", Mineable{3.f, false});
        registry.add("minecraft:waxed_exposed_copper", Mineable{3.f, false});
        registry.add("minecraft:waxed_weathered_copper", Mineable{3.f, false});
        registry.add("minecraft:waxed_oxidized_copper", Mineable{3.f, false});
        registry.add("minecraft:copper_grate", Mineable{3.f, false});
        registry.add("minecraft:exposed_copper_grate", Mineable{3.f, false});
        registry.add("minecraft:weathered_copper_grate", Mineable{3.f, false});
        registry.add("minecraft:oxidized_copper_grate", Mineable{3.f, false});
        registry.add("minecraft:waxed_copper_grate", Mineable{3.f, false});
        registry.add("minecraft:waxed_exposed_copper_grate", Mineable{3.f, false});
        registry.add("minecraft:waxed_weathered_copper_grate", Mineable{3.f, false});
        registry.add("minecraft:waxed_oxidized_copper_grate", Mineable{3.f, false});
        registry.add("minecraft:cut_copper", Mineable{3.f, false});
        registry.add("minecraft:exposed_cut_copper", Mineable{3.f, false});
        registry.add("minecraft:weathered_cut_copper", Mineable{3.f, false});
        registry.add("minecraft:oxidized_cut_copper", Mineable{3.f, false});
        registry.add("minecraft:waxed_cut_copper", Mineable{3.f, false});
        registry.add("minecraft:waxed_exposed_cut_copper", Mineable{3.f, false});
        registry.add("minecraft:waxed_weathered_cut_copper", Mineable{3.f, false});
        registry.add("minecraft:waxed_oxidized_cut_copper", Mineable{3.f, false});
        registry.add("minecraft:chiseled_copper", Mineable{3.f, false});
        registry.add("minecraft:exposed_chiseled_copper", Mineable{3.f, false});
        registry.add("minecraft:weathered_chiseled_copper", Mineable{3.f, false});
        registry.add("minecraft:oxidized_chiseled_copper", Mineable{3.f, false});
        registry.add("minecraft:waxed_chiseled_copper", Mineable{3.f, false});
        registry.add("minecraft:waxed_exposed_chiseled_copper", Mineable{3.f, false});
        registry.add("minecraft:waxed_oxidized_chiseled_copper", Mineable{3.f, false});
        registry.add("minecraft:waxed_weathered_chiseled_copper", Mineable{3.f, false});
        registry.add("minecraft:copper_bulb", {LIT, POWERED_BIT}, Mineable{3.f, false});
        registry.add("minecraft:exposed_copper_bulb", {LIT, POWERED_BIT}, Mineable{3.f, false});
        registry.add("minecraft:weathered_copper_bulb", {LIT, POWERED_BIT}, Mineable{3.f, false});
        registry.add("minecraft:oxidized_copper_bulb", {LIT, POWERED_BIT}, Mineable{3.f, false});
        registry.add("minecraft:waxed_copper_bulb", {LIT, POWERED_BIT}, Mineable{3.f, false});
        registry.add("minecraft:waxed_exposed_copper_bulb", {LIT, POWERED_BIT}, Mineable{3.f, false});
        registry.add("minecraft:waxed_weathered_copper_bulb", {LIT, POWERED_BIT}, Mineable{3.f, false});
        registry.add("minecraft:waxed_oxidized_copper_bulb", {LIT, POWERED_BIT}, Mineable{3.f, false});

        registry.add("minecraft:iron_block", Mineable{5.f, false});
        registry.add("minecraft:gold_block", Mineable{3.f, false});
        registry.add("minecraft:emerald_block", Mineable{5.f, false});
        registry.add("minecraft:diamond_block", Mineable{5.f, false});
        registry.add("minecraft:lapis_block", Mineable{3.f, false});
        registry.add("minecraft:raw_copper_block", Mineable{5.f, false});
        registry.add("minecraft:raw_iron_block", Mineable{5.f, false});
        registry.add("minecraft:raw_gold_block", Mineable{5.f, false});
        registry.add("minecraft:quartz_block", {PILLAR_AXIS}, Mineable{0.8f, false});
        registry.add("minecraft:quartz_bricks", Mineable{0.8f, false});
        registry.add("minecraft:quartz_pillar", {PILLAR_AXIS}, Mineable{0.8f, false});
        registry.add("minecraft:chiseled_quartz_block", {PILLAR_AXIS}, Mineable{0.8f, false});
        registry.add("minecraft:smooth_quartz", {PILLAR_AXIS}, Mineable{2.f, false});
        registry.add("minecraft:prismarine", Mineable{1.5f, false});
        registry.add("minecraft:prismarine_bricks", Mineable{1.5f, false});
        registry.add("minecraft:dark_prismarine", Mineable{1.5f, false});
        registry.add("minecraft:slime", Mineable{0.f});
        registry.add("minecraft:honey_block", Mineable{0.f});
        registry.add("minecraft:honeycomb_block", Mineable{0.6f});
        registry.add("minecraft:resin_block", Mineable{0.f});
        registry.add("minecraft:hay_block", {DEPRECATED, PILLAR_AXIS}, Mineable{0.5f});
        registry.add("minecraft:bone_block", {DEPRECATED, PILLAR_AXIS}, Mineable{2.f, false});
        registry.add("minecraft:resin_bricks", Mineable{1.5f, false});
        registry.add("minecraft:chiseled_resin_bricks", Mineable{1.5f, false});
        registry.add("minecraft:nether_brick", Mineable{2.f, false});
        registry.add("minecraft:red_nether_brick", Mineable{2.f, false});
        registry.add("minecraft:chiseled_nether_bricks", Mineable{2.f, false});
        registry.add("minecraft:cracked_nether_bricks", Mineable{2.f, false});
        registry.add("minecraft:netherite_block", Mineable{50.f, false});
        registry.add("minecraft:lodestone", Mineable{3.5f, false});

        // wool
        registry.add("minecraft:white_wool", Mineable{0.8f});
        registry.add("minecraft:light_gray_wool", Mineable{0.8f});
        registry.add("minecraft:gray_wool", Mineable{0.8f});
        registry.add("minecraft:black_wool", Mineable{0.8f});
        registry.add("minecraft:brown_wool", Mineable{0.8f});
        registry.add("minecraft:red_wool", Mineable{0.8f});
        registry.add("minecraft:orange_wool", Mineable{0.8f});
        registry.add("minecraft:yellow_wool", Mineable{0.8f});
        registry.add("minecraft:lime_wool", Mineable{0.8f});
        registry.add("minecraft:green_wool", Mineable{0.8f});
        registry.add("minecraft:cyan_wool", Mineable{0.8f});
        registry.add("minecraft:light_blue_wool", Mineable{0.8f});
        registry.add("minecraft:blue_wool", Mineable{0.8f});
        registry.add("minecraft:purple_wool", Mineable{0.8f});
        registry.add("minecraft:magenta_wool", Mineable{0.8f});
        registry.add("minecraft:pink_wool", Mineable{0.8f});

        // woolCarpet
        registry.add("minecraft:white_carpet", Mineable{0.1f});
        registry.add("minecraft:light_gray_carpet", Mineable{0.1f});
        registry.add("minecraft:gray_carpet", Mineable{0.1f});
        registry.add("minecraft:black_carpet", Mineable{0.1f});
        registry.add("minecraft:brown_carpet", Mineable{0.1f});
        registry.add("minecraft:red_carpet", Mineable{0.1f});
        registry.add("minecraft:orange_carpet", Mineable{0.1f});
        registry.add("minecraft:yellow_carpet", Mineable{0.1f});
        registry.add("minecraft:lime_carpet", Mineable{0.1f});
        registry.add("minecraft:green_carpet", Mineable{0.1f});
        registry.add("minecraft:cyan_carpet", Mineable{0.1f});
        registry.add("minecraft:light_blue_carpet", Mineable{0.1f});
        registry.add("minecraft:blue_carpet", Mineable{0.1f});
        registry.add("minecraft:purple_carpet", Mineable{0.1f});
        registry.add("minecraft:magenta_carpet", Mineable{0.1f});
        registry.add("minecraft:pink_carpet", Mineable{0.1f});

        // concretePowder
        registry.add("minecraft:white_concrete_powder", Mineable{0.5f});
        registry.add("minecraft:light_gray_concrete_powder", Mineable{0.5f});
        registry.add("minecraft:gray_concrete_powder", Mineable{0.5f});
        registry.add("minecraft:black_concrete_powder", Mineable{0.5f});
        registry.add("minecraft:brown_concrete_powder", Mineable{0.5f});
        registry.add("minecraft:red_concrete_powder", Mineable{0.5f});
        registry.add("minecraft:orange_concrete_powder", Mineable{0.5f});
        registry.add("minecraft:yellow_concrete_powder", Mineable{0.5f});
        registry.add("minecraft:lime_concrete_powder", Mineable{0.5f});
        registry.add("minecraft:green_concrete_powder", Mineable{0.5f});
        registry.add("minecraft:cyan_concrete_powder", Mineable{0.5f});
        registry.add("minecraft:light_blue_concrete_powder", Mineable{0.5f});
        registry.add("minecraft:blue_concrete_powder", Mineable{0.5f});
        registry.add("minecraft:purple_concrete_powder", Mineable{0.5f});
        registry.add("minecraft:magenta_concrete_powder", Mineable{0.5f});
        registry.add("minecraft:pink_concrete_powder", Mineable{0.5f});

        // concrete
        registry.add("minecraft:white_concrete", Mineable{1.8f, false});
        registry.add("minecraft:light_gray_concrete", Mineable{1.8f, false});
        registry.add("minecraft:gray_concrete", Mineable{1.8f, false});
        registry.add("minecraft:black_concrete", Mineable{1.8f, false});
        registry.add("minecraft:brown_concrete", Mineable{1.8f, false});
        registry.add("minecraft:red_concrete", Mineable{1.8f, false});
        registry.add("minecraft:orange_concrete", Mineable{1.8f, false});
        registry.add("minecraft:yellow_concrete", Mineable{1.8f, false});
        registry.add("minecraft:lime_concrete", Mineable{1.8f, false});
        registry.add("minecraft:green_concrete", Mineable{1.8f, false});
        registry.add("minecraft:cyan_concrete", Mineable{1.8f, false});
        registry.add("minecraft:light_blue_concrete", Mineable{1.8f, false});
        registry.add("minecraft:blue_concrete", Mineable{1.8f, false});
        registry.add("minecraft:purple_concrete", Mineable{1.8f, false});
        registry.add("minecraft:magenta_concrete", Mineable{1.8f, false});
        registry.add("minecraft:pink_concrete", Mineable{1.8f, false});

        // stainedClay
        registry.add("minecraft:hardened_clay", Mineable{1.25f, false});
        registry.add("minecraft:white_terracotta", Mineable{1.25f, false});
        registry.add("minecraft:light_gray_terracotta", Mineable{1.25f, false});
        registry.add("minecraft:gray_terracotta", Mineable{1.25f, false});
        registry.add("minecraft:black_terracotta", Mineable{1.25f, false});
        registry.add("minecraft:brown_terracotta", Mineable{1.25f, false});
        registry.add("minecraft:red_terracotta", Mineable{1.25f, false});
        registry.add("minecraft:orange_terracotta", Mineable{1.25f, false});
        registry.add("minecraft:yellow_terracotta", Mineable{1.25f, false});
        registry.add("minecraft:lime_terracotta", Mineable{1.25f, false});
        registry.add("minecraft:green_terracotta", Mineable{1.25f, false});
        registry.add("minecraft:cyan_terracotta", Mineable{1.25f, false});
        registry.add("minecraft:light_blue_terracotta", Mineable{1.25f, false});
        registry.add("minecraft:blue_terracotta", Mineable{1.25f, false});
        registry.add("minecraft:purple_terracotta", Mineable{1.25f, false});
        registry.add("minecraft:magenta_terracotta", Mineable{1.25f, false});
        registry.add("minecraft:pink_terracotta", Mineable{1.25f, false});

        // glazedTerracotta
        registry.add("minecraft:white_glazed_terracotta", {FACING_DIRECTION}, Mineable{1.4f, false});
        registry.add("minecraft:silver_glazed_terracotta", {FACING_DIRECTION}, Mineable{1.4f, false});
        registry.add("minecraft:gray_glazed_terracotta", {FACING_DIRECTION}, Mineable{1.4f, false});
        registry.add("minecraft:black_glazed_terracotta", {FACING_DIRECTION}, Mineable{1.4f, false});
        registry.add("minecraft:brown_glazed_terracotta", {FACING_DIRECTION}, Mineable{1.4f, false});
        registry.add("minecraft:red_glazed_terracotta", {FACING_DIRECTION}, Mineable{1.4f, false});
        registry.add("minecraft:orange_glazed_terracotta", {FACING_DIRECTION}, Mineable{1.4f, false});
        registry.add("minecraft:yellow_glazed_terracotta", {FACING_DIRECTION}, Mineable{1.4f, false});
        registry.add("minecraft:lime_glazed_terracotta", {FACING_DIRECTION}, Mineable{1.4f, false});
        registry.add("minecraft:green_glazed_terracotta", {FACING_DIRECTION}, Mineable{1.4f, false});
        registry.add("minecraft:cyan_glazed_terracotta", {FACING_DIRECTION}, Mineable{1.4f, false});
        registry.add("minecraft:light_blue_glazed_terracotta", {FACING_DIRECTION}, Mineable{1.4f, false});
        registry.add("minecraft:blue_glazed_terracotta", {FACING_DIRECTION}, Mineable{1.4f, false});
        registry.add("minecraft:purple_glazed_terracotta", {FACING_DIRECTION}, Mineable{1.4f, false});
        registry.add("minecraft:magenta_glazed_terracotta", {FACING_DIRECTION}, Mineable{1.4f, false});
        registry.add("minecraft:pink_glazed_terracotta", {FACING_DIRECTION}, Mineable{1.4f, false});

        registry.add("minecraft:purpur_block", {PILLAR_AXIS}, Mineable{1.5f, false});
        registry.add("minecraft:purpur_pillar", {PILLAR_AXIS}, Mineable{1.5f, false});
        registry.add("minecraft:packed_mud", Mineable{1.f});
        registry.add("minecraft:mud_bricks", Mineable{1.5f, false});

        // element
        registry.add("minecraft:element_0", Mineable{0.f});
        registry.add("minecraft:element_1", Mineable{0.f});
        registry.add("minecraft:element_2", Mineable{0.f});
        registry.add("minecraft:element_3", Mineable{0.f});
        registry.add("minecraft:element_4", Mineable{0.f});
        registry.add("minecraft:element_5", Mineable{0.f});
        registry.add("minecraft:element_6", Mineable{0.f});
        registry.add("minecraft:element_7", Mineable{0.f});
        registry.add("minecraft:element_8", Mineable{0.f});
        registry.add("minecraft:element_9", Mineable{0.f});
        registry.add("minecraft:element_10", Mineable{0.f});
        registry.add("minecraft:element_11", Mineable{0.f});
        registry.add("minecraft:element_12", Mineable{0.f});
        registry.add("minecraft:element_13", Mineable{0.f});
        registry.add("minecraft:element_14", Mineable{0.f});
        registry.add("minecraft:element_15", Mineable{0.f});
        registry.add("minecraft:element_16", Mineable{0.f});
        registry.add("minecraft:element_17", Mineable{0.f});
        registry.add("minecraft:element_18", Mineable{0.f});
        registry.add("minecraft:element_19", Mineable{0.f});
        registry.add("minecraft:element_20", Mineable{0.f});
        registry.add("minecraft:element_21", Mineable{0.f});
        registry.add("minecraft:element_22", Mineable{0.f});
        registry.add("minecraft:element_23", Mineable{0.f});
        registry.add("minecraft:element_24", Mineable{0.f});
        registry.add("minecraft:element_25", Mineable{0.f});
        registry.add("minecraft:element_26", Mineable{0.f});
        registry.add("minecraft:element_27", Mineable{0.f});
        registry.add("minecraft:element_28", Mineable{0.f});
        registry.add("minecraft:element_29", Mineable{0.f});
        registry.add("minecraft:element_30", Mineable{0.f});
        registry.add("minecraft:element_31", Mineable{0.f});
        registry.add("minecraft:element_32", Mineable{0.f});
        registry.add("minecraft:element_33", Mineable{0.f});
        registry.add("minecraft:element_34", Mineable{0.f});
        registry.add("minecraft:element_35", Mineable{0.f});
        registry.add("minecraft:element_36", Mineable{0.f});
        registry.add("minecraft:element_37", Mineable{0.f});
        registry.add("minecraft:element_38", Mineable{0.f});
        registry.add("minecraft:element_39", Mineable{0.f});
        registry.add("minecraft:element_40", Mineable{0.f});
        registry.add("minecraft:element_41", Mineable{0.f});
        registry.add("minecraft:element_42", Mineable{0.f});
        registry.add("minecraft:element_43", Mineable{0.f});
        registry.add("minecraft:element_44", Mineable{0.f});
        registry.add("minecraft:element_45", Mineable{0.f});
        registry.add("minecraft:element_46", Mineable{0.f});
        registry.add("minecraft:element_47", Mineable{0.f});
        registry.add("minecraft:element_48", Mineable{0.f});
        registry.add("minecraft:element_49", Mineable{0.f});
        registry.add("minecraft:element_50", Mineable{0.f});
        registry.add("minecraft:element_51", Mineable{0.f});
        registry.add("minecraft:element_52", Mineable{0.f});
        registry.add("minecraft:element_53", Mineable{0.f});
        registry.add("minecraft:element_54", Mineable{0.f});
        registry.add("minecraft:element_55", Mineable{0.f});
        registry.add("minecraft:element_56", Mineable{0.f});
        registry.add("minecraft:element_57", Mineable{0.f});
        registry.add("minecraft:element_58", Mineable{0.f});
        registry.add("minecraft:element_59", Mineable{0.f});
        registry.add("minecraft:element_60", Mineable{0.f});
        registry.add("minecraft:element_61", Mineable{0.f});
        registry.add("minecraft:element_62", Mineable{0.f});
        registry.add("minecraft:element_63", Mineable{0.f});
        registry.add("minecraft:element_64", Mineable{0.f});
        registry.add("minecraft:element_65", Mineable{0.f});
        registry.add("minecraft:element_66", Mineable{0.f});
        registry.add("minecraft:element_67", Mineable{0.f});
        registry.add("minecraft:element_68", Mineable{0.f});
        registry.add("minecraft:element_69", Mineable{0.f});
        registry.add("minecraft:element_70", Mineable{0.f});
        registry.add("minecraft:element_71", Mineable{0.f});
        registry.add("minecraft:element_72", Mineable{0.f});
        registry.add("minecraft:element_73", Mineable{0.f});
        registry.add("minecraft:element_74", Mineable{0.f});
        registry.add("minecraft:element_75", Mineable{0.f});
        registry.add("minecraft:element_76", Mineable{0.f});
        registry.add("minecraft:element_77", Mineable{0.f});
        registry.add("minecraft:element_78", Mineable{0.f});
        registry.add("minecraft:element_79", Mineable{0.f});
        registry.add("minecraft:element_80", Mineable{0.f});
        registry.add("minecraft:element_81", Mineable{0.f});
        registry.add("minecraft:element_82", Mineable{0.f});
        registry.add("minecraft:element_83", Mineable{0.f});
        registry.add("minecraft:element_84", Mineable{0.f});
        registry.add("minecraft:element_85", Mineable{0.f});
        registry.add("minecraft:element_86", Mineable{0.f});
        registry.add("minecraft:element_87", Mineable{0.f});
        registry.add("minecraft:element_88", Mineable{0.f});
        registry.add("minecraft:element_89", Mineable{0.f});
        registry.add("minecraft:element_90", Mineable{0.f});
        registry.add("minecraft:element_91", Mineable{0.f});
        registry.add("minecraft:element_92", Mineable{0.f});
        registry.add("minecraft:element_93", Mineable{0.f});
        registry.add("minecraft:element_94", Mineable{0.f});
        registry.add("minecraft:element_95", Mineable{0.f});
        registry.add("minecraft:element_96", Mineable{0.f});
        registry.add("minecraft:element_97", Mineable{0.f});
        registry.add("minecraft:element_98", Mineable{0.f});
        registry.add("minecraft:element_99", Mineable{0.f});
        registry.add("minecraft:element_100", Mineable{0.f});
        registry.add("minecraft:element_101", Mineable{0.f});
        registry.add("minecraft:element_102", Mineable{0.f});
        registry.add("minecraft:element_103", Mineable{0.f});
        registry.add("minecraft:element_104", Mineable{0.f});
        registry.add("minecraft:element_105", Mineable{0.f});
        registry.add("minecraft:element_106", Mineable{0.f});
        registry.add("minecraft:element_107", Mineable{0.f});
        registry.add("minecraft:element_108", Mineable{0.f});
        registry.add("minecraft:element_109", Mineable{0.f});
        registry.add("minecraft:element_110", Mineable{0.f});
        registry.add("minecraft:element_111", Mineable{0.f});
        registry.add("minecraft:element_112", Mineable{0.f});
        registry.add("minecraft:element_113", Mineable{0.f});
        registry.add("minecraft:element_114", Mineable{0.f});
        registry.add("minecraft:element_115", Mineable{0.f});
        registry.add("minecraft:element_116", Mineable{0.f});
        registry.add("minecraft:element_117", Mineable{0.f});
        registry.add("minecraft:element_118", Mineable{0.f});
    }
}  // namespace gc::world
