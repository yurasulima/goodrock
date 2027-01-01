#include "Blocks.hpp"

#include <initializer_list>
#include <string_view>

#include "BlockRegistry.hpp"

namespace gc::world {
    namespace {
        // Властивості блоків. Перше значення кожної стоїть у стані, який ставить предмет
        constexpr auto AGE_BIT = flag("age_bit");
        constexpr auto CARDINAL_DIRECTION = words("minecraft:cardinal_direction", {"south", "west", "north", "east"});
        constexpr auto CONNECTION_EAST = flag("minecraft:connection_east");
        constexpr auto CONNECTION_NORTH = flag("minecraft:connection_north");
        constexpr auto CONNECTION_SOUTH = flag("minecraft:connection_south");
        constexpr auto CONNECTION_WEST = flag("minecraft:connection_west");
        constexpr auto DIRECTION = number("direction", 3);
        constexpr auto DOOR_HINGE_BIT = flag("door_hinge_bit");
        constexpr auto FACING_DIRECTION = number("facing_direction", 5);
        constexpr auto GROUND_SIGN_DIRECTION = number("ground_sign_direction", 15);
        constexpr auto HANGING = flag("hanging");
        constexpr auto IN_WALL_BIT = flag("in_wall_bit");
        constexpr auto INFINIBURN_BIT = flag("infiniburn_bit");
        constexpr auto ITEM_FRAME_MAP_BIT = flag("item_frame_map_bit");
        constexpr auto ITEM_FRAME_PHOTO_BIT = flag("item_frame_photo_bit");
        constexpr auto LIQUID_DEPTH = number("liquid_depth", 15);
        constexpr auto OPEN_BIT = flag("open_bit");
        constexpr auto PERSISTENT_BIT = flag("persistent_bit");
        constexpr auto PILLAR_AXIS = words("pillar_axis", {"y", "x", "z"});
        constexpr auto PROPAGULE_STAGE = number("propagule_stage", 4);
        constexpr auto UPDATE_BIT = flag("update_bit");
        constexpr auto UPPER_BLOCK_BIT = flag("upper_block_bit");
        constexpr auto UPSIDE_DOWN_BIT = flag("upside_down_bit");
        constexpr auto WALL_EAST = words("wall_connection_type_east", {"none", "short", "tall"});
        constexpr auto WALL_NORTH = words("wall_connection_type_north", {"none", "short", "tall"});
        constexpr auto WALL_SOUTH = words("wall_connection_type_south", {"none", "short", "tall"});
        constexpr auto WALL_WEST = words("wall_connection_type_west", {"none", "short", "tall"});
        constexpr auto WALL_POST_BIT = flag("wall_post_bit");
        constexpr auto WEIRDO_DIRECTION = number("weirdo_direction", 3);
        constexpr auto MOISTURIZED_AMOUNT = number("moisturized_amount", 7);
        constexpr auto CORNER =
                words("minecraft:corner", {"none", "inner_left", "inner_right", "outer_left", "outer_right"});
        constexpr auto GROWTH = number("growth", 7);
        constexpr auto VERTICAL_HALF = words("minecraft:vertical_half", {"bottom", "top"});
        // де блок, на якому тримається факел; «top»: під ним
        constexpr auto TORCH_FACING_DIRECTION =
                words("torch_facing_direction", {"unknown", "west", "east", "north", "south", "top"});
        // двері й люки всіх видів мають однакові властивості
        constexpr std::initializer_list<BlockProperty> DOOR{
            DOOR_HINGE_BIT, CARDINAL_DIRECTION, OPEN_BIT,
            UPPER_BLOCK_BIT
        };
        constexpr auto HEAD_PIECE_BIT = flag("head_piece_bit");
        constexpr auto OCCUPIED_BIT = flag("occupied_bit");
        constexpr auto PORTAL_AXIS = words("portal_axis", {"unknown", "x", "z"});


        constexpr std::initializer_list<BlockProperty> LEAVES{PERSISTENT_BIT, UPDATE_BIT};
        constexpr std::initializer_list<BlockProperty> TRAPDOOR{DIRECTION, OPEN_BIT, UPSIDE_DOWN_BIT};
        constexpr std::initializer_list<BlockProperty> STAIRS{CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION};
        constexpr std::initializer_list<BlockProperty> FENCE{
            CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST
        };
        constexpr std::initializer_list<BlockProperty> FENCE_GATE{IN_WALL_BIT, CARDINAL_DIRECTION, OPEN_BIT};
        constexpr std::initializer_list<BlockProperty> WALL{WALL_EAST, WALL_NORTH, WALL_SOUTH, WALL_WEST, WALL_POST_BIT};
        // колоди й стовбури, кора з усіх боків, обтесані: усі лягають однаково
        constexpr std::string_view LOGS[]{
            "minecraft:oak_log", "minecraft:stripped_oak_log",
            "minecraft:spruce_log", "minecraft:stripped_spruce_log",
            "minecraft:birch_log", "minecraft:stripped_birch_log",
            "minecraft:jungle_log", "minecraft:stripped_jungle_log",
            "minecraft:acacia_log", "minecraft:stripped_acacia_log",
            "minecraft:dark_oak_log", "minecraft:stripped_dark_oak_log",
            "minecraft:mangrove_log", "minecraft:stripped_mangrove_log",
            "minecraft:poplar_log", "minecraft:stripped_poplar_log",
            "minecraft:cherry_log", "minecraft:stripped_cherry_log",
            "minecraft:pale_oak_log", "minecraft:stripped_pale_oak_log",
            "minecraft:crimson_stem", "minecraft:stripped_crimson_stem",
            "minecraft:warped_stem", "minecraft:stripped_warped_stem",
            "minecraft:oak_wood", "minecraft:stripped_oak_wood",
            "minecraft:spruce_wood", "minecraft:stripped_spruce_wood",
            "minecraft:birch_wood", "minecraft:stripped_birch_wood",
            "minecraft:jungle_wood", "minecraft:stripped_jungle_wood",
            "minecraft:acacia_wood", "minecraft:stripped_acacia_wood",
            "minecraft:dark_oak_wood", "minecraft:stripped_dark_oak_wood",
            "minecraft:mangrove_wood", "minecraft:stripped_mangrove_wood",
            "minecraft:poplar_wood", "minecraft:stripped_poplar_wood",
            "minecraft:cherry_wood", "minecraft:stripped_cherry_wood",
            "minecraft:pale_oak_wood", "minecraft:stripped_pale_oak_wood",
            "minecraft:crimson_hyphae", "minecraft:stripped_crimson_hyphae",
            "minecraft:warped_hyphae", "minecraft:stripped_warped_hyphae",
            "minecraft:bamboo_block", "minecraft:stripped_bamboo_block"
        };
        constexpr std::string_view FENCES[]{
            "minecraft:oak_fence", "minecraft:spruce_fence",
            "minecraft:birch_fence", "minecraft:jungle_fence",
            "minecraft:acacia_fence", "minecraft:dark_oak_fence",
            "minecraft:mangrove_fence", "minecraft:poplar_fence",
            "minecraft:cherry_fence", "minecraft:pale_oak_fence",
            "minecraft:bamboo_fence", "minecraft:crimson_fence",
            "minecraft:warped_fence"
        };
        struct GlassKind {
            std::string_view block;
            std::string_view pane;
        };
        constexpr GlassKind STAINED_GLASS[]{
            {"minecraft:white_stained_glass", "minecraft:white_stained_glass_pane"},
            {"minecraft:light_gray_stained_glass", "minecraft:light_gray_stained_glass_pane"},
            {"minecraft:gray_stained_glass", "minecraft:gray_stained_glass_pane"},
            {"minecraft:black_stained_glass", "minecraft:black_stained_glass_pane"},
            {"minecraft:brown_stained_glass", "minecraft:brown_stained_glass_pane"},
            {"minecraft:red_stained_glass", "minecraft:red_stained_glass_pane"},
            {"minecraft:orange_stained_glass", "minecraft:orange_stained_glass_pane"},
            {"minecraft:yellow_stained_glass", "minecraft:yellow_stained_glass_pane"},
            {"minecraft:lime_stained_glass", "minecraft:lime_stained_glass_pane"},
            {"minecraft:green_stained_glass", "minecraft:green_stained_glass_pane"},
            {"minecraft:cyan_stained_glass", "minecraft:cyan_stained_glass_pane"},
            {"minecraft:light_blue_stained_glass", "minecraft:light_blue_stained_glass_pane"},
            {"minecraft:blue_stained_glass", "minecraft:blue_stained_glass_pane"},
            {"minecraft:purple_stained_glass", "minecraft:purple_stained_glass_pane"},
            {"minecraft:magenta_stained_glass", "minecraft:magenta_stained_glass_pane"},
            {"minecraft:pink_stained_glass", "minecraft:pink_stained_glass_pane"},
        };
        constexpr std::string_view FENCE_GATES[]{
            "minecraft:fence_gate", "minecraft:spruce_fence_gate",
            "minecraft:birch_fence_gate", "minecraft:jungle_fence_gate",
            "minecraft:acacia_fence_gate", "minecraft:dark_oak_fence_gate",
            "minecraft:mangrove_fence_gate", "minecraft:poplar_fence_gate",
            "minecraft:cherry_fence_gate", "minecraft:pale_oak_fence_gate",
            "minecraft:bamboo_fence_gate", "minecraft:crimson_fence_gate",
            "minecraft:warped_fence_gate"
        };
        constexpr std::string_view SAPLINGS[]{
            "minecraft:oak_sapling", "minecraft:spruce_sapling",
            "minecraft:birch_sapling", "minecraft:jungle_sapling",
            "minecraft:acacia_sapling", "minecraft:dark_oak_sapling",
            "minecraft:poplar_sapling", "minecraft:cherry_sapling",
            "minecraft:pale_oak_sapling"
        };

        constexpr std::string_view WOOL_STAIRS[]{
            "minecraft:white_wool_stairs", "minecraft:light_gray_wool_stairs",
            "minecraft:gray_wool_stairs", "minecraft:black_wool_stairs",
            "minecraft:brown_wool_stairs", "minecraft:red_wool_stairs",
            "minecraft:orange_wool_stairs", "minecraft:yellow_wool_stairs",
            "minecraft:lime_wool_stairs", "minecraft:green_wool_stairs",
            "minecraft:cyan_wool_stairs", "minecraft:light_blue_wool_stairs",
            "minecraft:blue_wool_stairs", "minecraft:purple_wool_stairs",
            "minecraft:magenta_wool_stairs", "minecraft:pink_wool_stairs",
        };

        constexpr std::string_view CONCRETE_STAIRS[]{
            "minecraft:white_concrete_stairs", "minecraft:light_gray_concrete_stairs",
            "minecraft:gray_concrete_stairs", "minecraft:black_concrete_stairs",
            "minecraft:brown_concrete_stairs", "minecraft:red_concrete_stairs",
            "minecraft:orange_concrete_stairs", "minecraft:yellow_concrete_stairs",
            "minecraft:lime_concrete_stairs", "minecraft:green_concrete_stairs",
            "minecraft:cyan_concrete_stairs", "minecraft:light_blue_concrete_stairs",
            "minecraft:blue_concrete_stairs", "minecraft:purple_concrete_stairs",
            "minecraft:magenta_concrete_stairs", "minecraft:pink_concrete_stairs",
        };

        // більшість сходинок знімає будь-яке кайло, тому інструмент вказано лише там, де він інший
        struct StairsKind {
            std::string_view name;
            float hardness;
            ToolKind tool = ToolKind::PICKAXE;
            ToolTier tier = ToolTier::WOOD;
        };

        constexpr StairsKind STAIRS_KINDS[]{
            {"minecraft:mossy_stone_brick_stairs", 1.5f},
            {"minecraft:smooth_sandstone_stairs", 2.f},
            {"minecraft:red_sandstone_stairs", 0.8f},
            {"minecraft:smooth_red_sandstone_stairs", 2.f},
            {"minecraft:granite_stairs", 1.5f},
            {"minecraft:polished_granite_stairs", 1.5f},
            {"minecraft:diorite_stairs", 1.5f},
            {"minecraft:polished_diorite_stairs", 1.5f},
            {"minecraft:andesite_stairs", 1.5f},
            {"minecraft:polished_andesite_stairs", 1.5f},
            {"minecraft:nether_brick_stairs", 2.f},
            {"minecraft:red_nether_brick_stairs", 2.f},
            {"minecraft:quartz_stairs", 0.8f},
            {"minecraft:smooth_quartz_stairs", 2.f},
            {"minecraft:purpur_stairs", 1.5f},
            {"minecraft:prismarine_stairs", 1.5f},
            {"minecraft:dark_prismarine_stairs", 1.5f},
            {"minecraft:blackstone_stairs", 1.5f},
            {"minecraft:polished_blackstone_stairs", 2.f},
            {"minecraft:polished_blackstone_brick_stairs", 1.5f},
            {"minecraft:polished_deepslate_stairs", 3.5f},
            {"minecraft:deepslate_tile_stairs", 3.5f},
            {"minecraft:deepslate_brick_stairs", 3.5f},
            {"minecraft:tuff_stairs", 1.5f},
            {"minecraft:polished_tuff_stairs", 1.5f},
            {"minecraft:tuff_brick_stairs", 1.5f},
            {"minecraft:cinnabar_stairs", 1.5f},
            {"minecraft:polished_cinnabar_stairs", 1.5f},
            {"minecraft:cinnabar_brick_stairs", 1.5f},
            {"minecraft:sulfur_stairs", 1.5f},
            {"minecraft:polished_sulfur_stairs", 1.5f},
            {"minecraft:sulfur_brick_stairs", 1.5f},
            {"minecraft:calcite_stairs", 0.75f},
            {"minecraft:polished_calcite_stairs", 0.75f},
            {"minecraft:polished_calcite_brick_stairs", 0.75f},
            {"minecraft:mud_brick_stairs", 1.5f},
            {"minecraft:packed_ice_brick_stairs", 0.5f},
            {"minecraft:snow_brick_stairs", 0.5f, ToolKind::SHOVEL},
            {"minecraft:resin_brick_stairs", 1.5f},
            {"minecraft:cut_copper_stairs", 3.f, ToolKind::PICKAXE, ToolTier::STONE},
            {"minecraft:exposed_cut_copper_stairs", 3.f, ToolKind::PICKAXE, ToolTier::STONE},
            {"minecraft:weathered_cut_copper_stairs", 3.f, ToolKind::PICKAXE, ToolTier::STONE},
            {"minecraft:oxidized_cut_copper_stairs", 3.f, ToolKind::PICKAXE, ToolTier::STONE},
            {"minecraft:waxed_cut_copper_stairs", 3.f, ToolKind::PICKAXE, ToolTier::STONE},
            {"minecraft:waxed_exposed_cut_copper_stairs", 3.f, ToolKind::PICKAXE, ToolTier::STONE},
            {"minecraft:waxed_weathered_cut_copper_stairs", 3.f, ToolKind::PICKAXE, ToolTier::STONE},
            {"minecraft:waxed_oxidized_cut_copper_stairs", 3.f, ToolKind::PICKAXE, ToolTier::STONE},
            {"minecraft:end_brick_stairs", 3.f},
            {"minecraft:prismarine_bricks_stairs", 1.5f},
        };

        // кам'яний забір; випадає лише від інструмента, хоча б дерев'яного
        struct WallKind {
            std::string_view name;
            float hardness;
            ToolKind tool = ToolKind::PICKAXE;
        };

        constexpr WallKind WALL_KINDS[]{
            {"minecraft:cobblestone_wall", 2.f},
            {"minecraft:mossy_cobblestone_wall", 2.f},
            {"minecraft:granite_wall", 1.5f},
            {"minecraft:diorite_wall", 1.5f},
            {"minecraft:andesite_wall", 1.5f},
            {"minecraft:sandstone_wall", 0.8f},
            {"minecraft:red_sandstone_wall", 0.8f},
            {"minecraft:stone_brick_wall", 1.5f},
            {"minecraft:mossy_stone_brick_wall", 1.5f},
            {"minecraft:brick_wall", 2.f},
            {"minecraft:nether_brick_wall", 2.f},
            {"minecraft:red_nether_brick_wall", 2.f},
            {"minecraft:end_stone_brick_wall", 3.f},
            {"minecraft:prismarine_wall", 1.5f},
            {"minecraft:blackstone_wall", 1.5f},
            {"minecraft:polished_blackstone_wall", 2.f},
            {"minecraft:polished_blackstone_brick_wall", 1.5f},
            {"minecraft:cobbled_deepslate_wall", 3.5f},
            {"minecraft:deepslate_tile_wall", 3.5f},
            {"minecraft:polished_deepslate_wall", 3.5f},
            {"minecraft:deepslate_brick_wall", 3.5f},
            {"minecraft:tuff_wall", 1.5f},
            {"minecraft:tuff_brick_wall", 1.5f},
            {"minecraft:polished_tuff_wall", 1.5f},
            {"minecraft:cinnabar_wall", 1.5f},
            {"minecraft:polished_cinnabar_wall", 1.5f},
            {"minecraft:cinnabar_brick_wall", 1.5f},
            {"minecraft:sulfur_wall", 1.5f},
            {"minecraft:polished_sulfur_wall", 1.5f},
            {"minecraft:sulfur_brick_wall", 1.5f},
            {"minecraft:calcite_wall", 0.75f},
            {"minecraft:polished_calcite_wall", 0.75f},
            {"minecraft:polished_calcite_brick_wall", 0.75f},
            {"minecraft:mud_brick_wall", 1.5f},
            {"minecraft:packed_ice_brick_wall", 0.5f},
            {"minecraft:snow_brick_wall", 0.5f, ToolKind::SHOVEL},
            {"minecraft:resin_brick_wall", 1.5f},
        };

        // листя і саджанець, який з нього інколи випадає
        struct LeavesKind {
            std::string_view name;
            std::string_view sapling;
            float chance = 0.05f;
        };

        constexpr LeavesKind LEAVES_KINDS[]{
            {"minecraft:oak_leaves", "minecraft:oak_sapling"},
            {"minecraft:spruce_leaves", "minecraft:spruce_sapling"},
            {"minecraft:birch_leaves", "minecraft:birch_sapling"},
            {"minecraft:jungle_leaves", "minecraft:jungle_sapling", 0.025f},
            {"minecraft:acacia_leaves", "minecraft:acacia_sapling"},
            {"minecraft:dark_oak_leaves", "minecraft:dark_oak_sapling"},
            {"minecraft:mangrove_leaves", ""}, // її пагони ростуть під листям, а не випадають
            {"minecraft:red_poplar_leaves", "minecraft:poplar_sapling"},
            {"minecraft:orange_poplar_leaves", "minecraft:poplar_sapling"},
            {"minecraft:yellow_poplar_leaves", "minecraft:poplar_sapling"},
            {"minecraft:cherry_leaves", "minecraft:cherry_sapling"},
            {"minecraft:pale_oak_leaves", "minecraft:pale_oak_sapling"},
            {"minecraft:azalea_leaves", "minecraft:azalea"},
            {"minecraft:azalea_leaves_flowered", "minecraft:flowering_azalea"},
        };
        constexpr Mineable WOOL_SLAB{0.8f};
        constexpr Mineable WOODEN_SLAB{2.f, ToolKind::AXE};
        constexpr Mineable STONE_SLAB{2.f, ToolKind::PICKAXE, ToolTier::WOOD};
        constexpr Mineable DEEPSLATE_SLAB{3.5f, ToolKind::PICKAXE, ToolTier::WOOD};
        constexpr Mineable ROCK_SLAB{1.5f, ToolKind::PICKAXE, ToolTier::WOOD};
        constexpr Mineable CONCRETE_SLAB{1.8f, ToolKind::PICKAXE, ToolTier::WOOD};
        constexpr Mineable END_STONE_SLAB{3.f, ToolKind::PICKAXE, ToolTier::WOOD};
        constexpr Mineable COPPER_SLAB{3.f, ToolKind::PICKAXE, ToolTier::STONE};
        constexpr Mineable CALCITE_SLAB{0.75f, ToolKind::PICKAXE, ToolTier::WOOD};
        constexpr Mineable PACKED_ICE_SLAB{0.5f, ToolKind::PICKAXE, ToolTier::WOOD};
        constexpr Mineable SNOW_SLAB{0.5f, ToolKind::SHOVEL, ToolTier::WOOD};

        // полублок і цілий блок, яким він стає з другою половиною
        struct SlabKind {
            std::string_view name;
            std::string_view doubled;
            Mineable mineable;
        };

        constexpr SlabKind SLABS[]{
            {"minecraft:white_wool_slab", "minecraft:white_wool_double_slab", WOOL_SLAB},
            {"minecraft:red_wool_slab", "minecraft:red_wool_double_slab", WOOL_SLAB},
            {"minecraft:blue_wool_slab", "minecraft:blue_wool_double_slab", WOOL_SLAB},
            {"minecraft:oak_slab", "minecraft:oak_double_slab", WOODEN_SLAB},
            {"minecraft:spruce_slab", "minecraft:spruce_double_slab", WOODEN_SLAB},
            {"minecraft:birch_slab", "minecraft:birch_double_slab", WOODEN_SLAB},
            {"minecraft:jungle_slab", "minecraft:jungle_double_slab", WOODEN_SLAB},
            {"minecraft:acacia_slab", "minecraft:acacia_double_slab", WOODEN_SLAB},
            {"minecraft:dark_oak_slab", "minecraft:dark_oak_double_slab", WOODEN_SLAB},
            {"minecraft:cobblestone_slab", "minecraft:cobblestone_double_slab", STONE_SLAB},
            {"minecraft:normal_stone_slab", "minecraft:normal_stone_double_slab", STONE_SLAB},
            {"minecraft:smooth_stone_slab", "minecraft:smooth_stone_double_slab", STONE_SLAB},
            {"minecraft:mossy_cobblestone_slab", "minecraft:mossy_cobblestone_double_slab", STONE_SLAB},
            {"minecraft:stone_brick_slab", "minecraft:stone_brick_double_slab", STONE_SLAB},
            {"minecraft:brick_slab", "minecraft:brick_double_slab", STONE_SLAB},
            {"minecraft:sandstone_slab", "minecraft:sandstone_double_slab", STONE_SLAB},
            {"minecraft:cobbled_deepslate_slab", "minecraft:cobbled_deepslate_double_slab", DEEPSLATE_SLAB},
            {"minecraft:mangrove_slab", "minecraft:mangrove_double_slab", WOODEN_SLAB},
            {"minecraft:poplar_slab", "minecraft:poplar_double_slab", WOODEN_SLAB},
            {"minecraft:cherry_slab", "minecraft:cherry_double_slab", WOODEN_SLAB},
            {"minecraft:pale_oak_slab", "minecraft:pale_oak_double_slab", WOODEN_SLAB},
            {"minecraft:bamboo_slab", "minecraft:bamboo_double_slab", WOODEN_SLAB},
            {"minecraft:bamboo_mosaic_slab", "minecraft:bamboo_mosaic_double_slab", WOODEN_SLAB},
            {"minecraft:mossy_stone_brick_slab", "minecraft:mossy_stone_brick_double_slab", ROCK_SLAB},
            {"minecraft:cut_sandstone_slab", "minecraft:cut_sandstone_double_slab", STONE_SLAB},
            {"minecraft:smooth_sandstone_slab", "minecraft:smooth_sandstone_double_slab", STONE_SLAB},
            {"minecraft:red_sandstone_slab", "minecraft:red_sandstone_double_slab", STONE_SLAB},
            {"minecraft:cut_red_sandstone_slab", "minecraft:cut_red_sandstone_double_slab", STONE_SLAB},
            {"minecraft:smooth_red_sandstone_slab", "minecraft:smooth_red_sandstone_double_slab", STONE_SLAB},
            {"minecraft:granite_slab", "minecraft:granite_double_slab", ROCK_SLAB},
            {"minecraft:polished_granite_slab", "minecraft:polished_granite_double_slab", ROCK_SLAB},
            {"minecraft:diorite_slab", "minecraft:diorite_double_slab", ROCK_SLAB},
            {"minecraft:polished_diorite_slab", "minecraft:polished_diorite_double_slab", ROCK_SLAB},
            {"minecraft:andesite_slab", "minecraft:andesite_double_slab", ROCK_SLAB},
            {"minecraft:polished_andesite_slab", "minecraft:polished_andesite_double_slab", ROCK_SLAB},
            {"minecraft:nether_brick_slab", "minecraft:nether_brick_double_slab", STONE_SLAB},
            {"minecraft:red_nether_brick_slab", "minecraft:red_nether_brick_double_slab", STONE_SLAB},
            {"minecraft:end_stone_brick_slab", "minecraft:end_stone_brick_double_slab", END_STONE_SLAB},
            {"minecraft:quartz_slab", "minecraft:quartz_double_slab", STONE_SLAB},
            {"minecraft:smooth_quartz_slab", "minecraft:smooth_quartz_double_slab", STONE_SLAB},
            {"minecraft:purpur_slab", "minecraft:purpur_double_slab", STONE_SLAB},
            {"minecraft:prismarine_slab", "minecraft:prismarine_double_slab", ROCK_SLAB},
            {"minecraft:dark_prismarine_slab", "minecraft:dark_prismarine_double_slab", ROCK_SLAB},
            {"minecraft:prismarine_brick_slab", "minecraft:prismarine_brick_double_slab", ROCK_SLAB},
            {"minecraft:crimson_slab", "minecraft:crimson_double_slab", WOODEN_SLAB},
            {"minecraft:warped_slab", "minecraft:warped_double_slab", WOODEN_SLAB},
            {"minecraft:blackstone_slab", "minecraft:blackstone_double_slab", STONE_SLAB},
            {"minecraft:polished_blackstone_slab", "minecraft:polished_blackstone_double_slab", STONE_SLAB},
            {"minecraft:polished_blackstone_brick_slab", "minecraft:polished_blackstone_brick_double_slab", STONE_SLAB},
            {"minecraft:polished_deepslate_slab", "minecraft:polished_deepslate_double_slab", DEEPSLATE_SLAB},
            {"minecraft:deepslate_tile_slab", "minecraft:deepslate_tile_double_slab", DEEPSLATE_SLAB},
            {"minecraft:deepslate_brick_slab", "minecraft:deepslate_brick_double_slab", DEEPSLATE_SLAB},
            {"minecraft:tuff_slab", "minecraft:tuff_double_slab", ROCK_SLAB},
            {"minecraft:polished_tuff_slab", "minecraft:polished_tuff_double_slab", ROCK_SLAB},
            {"minecraft:tuff_brick_slab", "minecraft:tuff_brick_double_slab", ROCK_SLAB},
            {"minecraft:cinnabar_slab", "minecraft:cinnabar_double_slab", ROCK_SLAB},
            {"minecraft:polished_cinnabar_slab", "minecraft:polished_cinnabar_double_slab", ROCK_SLAB},
            {"minecraft:cinnabar_brick_slab", "minecraft:cinnabar_brick_double_slab", ROCK_SLAB},
            {"minecraft:sulfur_slab", "minecraft:sulfur_double_slab", ROCK_SLAB},
            {"minecraft:polished_sulfur_slab", "minecraft:polished_sulfur_double_slab", ROCK_SLAB},
            {"minecraft:sulfur_brick_slab", "minecraft:sulfur_brick_double_slab", ROCK_SLAB},
            {"minecraft:calcite_slab", "minecraft:calcite_double_slab", CALCITE_SLAB},
            {"minecraft:polished_calcite_slab", "minecraft:polished_calcite_double_slab", CALCITE_SLAB},
            {"minecraft:polished_calcite_brick_slab", "minecraft:polished_calcite_brick_double_slab", CALCITE_SLAB},
            {"minecraft:mud_brick_slab", "minecraft:mud_brick_double_slab", ROCK_SLAB},
            {"minecraft:packed_ice_brick_slab", "minecraft:packed_ice_brick_double_slab", PACKED_ICE_SLAB},
            {"minecraft:snow_brick_slab", "minecraft:snow_brick_double_slab", SNOW_SLAB},
            {"minecraft:resin_brick_slab", "minecraft:resin_brick_double_slab", ROCK_SLAB},
            {"minecraft:cut_copper_slab", "minecraft:double_cut_copper_slab", COPPER_SLAB},
            {"minecraft:exposed_cut_copper_slab", "minecraft:exposed_double_cut_copper_slab", COPPER_SLAB},
            {"minecraft:weathered_cut_copper_slab", "minecraft:weathered_double_cut_copper_slab", COPPER_SLAB},
            {"minecraft:oxidized_cut_copper_slab", "minecraft:oxidized_double_cut_copper_slab", COPPER_SLAB},
            {"minecraft:waxed_cut_copper_slab", "minecraft:waxed_double_cut_copper_slab", COPPER_SLAB},
            {"minecraft:waxed_exposed_cut_copper_slab", "minecraft:waxed_exposed_double_cut_copper_slab", COPPER_SLAB},
            {
                "minecraft:waxed_weathered_cut_copper_slab", "minecraft:waxed_weathered_double_cut_copper_slab",
                COPPER_SLAB
            },
            {
                "minecraft:waxed_oxidized_cut_copper_slab", "minecraft:waxed_oxidized_double_cut_copper_slab",
                COPPER_SLAB
            },
            {"minecraft:light_gray_wool_slab", "minecraft:light_gray_wool_double_slab", WOOL_SLAB},
            {"minecraft:gray_wool_slab", "minecraft:gray_wool_double_slab", WOOL_SLAB},
            {"minecraft:black_wool_slab", "minecraft:black_wool_double_slab", WOOL_SLAB},
            {"minecraft:brown_wool_slab", "minecraft:brown_wool_double_slab", WOOL_SLAB},
            {"minecraft:orange_wool_slab", "minecraft:orange_wool_double_slab", WOOL_SLAB},
            {"minecraft:yellow_wool_slab", "minecraft:yellow_wool_double_slab", WOOL_SLAB},
            {"minecraft:lime_wool_slab", "minecraft:lime_wool_double_slab", WOOL_SLAB},
            {"minecraft:green_wool_slab", "minecraft:green_wool_double_slab", WOOL_SLAB},
            {"minecraft:cyan_wool_slab", "minecraft:cyan_wool_double_slab", WOOL_SLAB},
            {"minecraft:light_blue_wool_slab", "minecraft:light_blue_wool_double_slab", WOOL_SLAB},
            {"minecraft:purple_wool_slab", "minecraft:purple_wool_double_slab", WOOL_SLAB},
            {"minecraft:magenta_wool_slab", "minecraft:magenta_wool_double_slab", WOOL_SLAB},
            {"minecraft:pink_wool_slab", "minecraft:pink_wool_double_slab", WOOL_SLAB},
            {"minecraft:white_concrete_slab", "minecraft:white_concrete_double_slab", CONCRETE_SLAB},
            {"minecraft:light_gray_concrete_slab", "minecraft:light_gray_concrete_double_slab", CONCRETE_SLAB},
            {"minecraft:gray_concrete_slab", "minecraft:gray_concrete_double_slab", CONCRETE_SLAB},
            {"minecraft:black_concrete_slab", "minecraft:black_concrete_double_slab", CONCRETE_SLAB},
            {"minecraft:brown_concrete_slab", "minecraft:brown_concrete_double_slab", CONCRETE_SLAB},
            {"minecraft:red_concrete_slab", "minecraft:red_concrete_double_slab", CONCRETE_SLAB},
            {"minecraft:orange_concrete_slab", "minecraft:orange_concrete_double_slab", CONCRETE_SLAB},
            {"minecraft:yellow_concrete_slab", "minecraft:yellow_concrete_double_slab", CONCRETE_SLAB},
            {"minecraft:lime_concrete_slab", "minecraft:lime_concrete_double_slab", CONCRETE_SLAB},
            {"minecraft:green_concrete_slab", "minecraft:green_concrete_double_slab", CONCRETE_SLAB},
            {"minecraft:cyan_concrete_slab", "minecraft:cyan_concrete_double_slab", CONCRETE_SLAB},
            {"minecraft:light_blue_concrete_slab", "minecraft:light_blue_concrete_double_slab", CONCRETE_SLAB},
            {"minecraft:blue_concrete_slab", "minecraft:blue_concrete_double_slab", CONCRETE_SLAB},
            {"minecraft:purple_concrete_slab", "minecraft:purple_concrete_double_slab", CONCRETE_SLAB},
            {"minecraft:magenta_concrete_slab", "minecraft:magenta_concrete_double_slab", CONCRETE_SLAB},
            {"minecraft:pink_concrete_slab", "minecraft:pink_concrete_double_slab", CONCRETE_SLAB},
        };
    } // namespace

    // Решта ванільних блоків з їхніми властивостями чекає в data/blocks.json
    BlockRegistry vanillaBlocks() {
        BlockRegistry registry;

        for (const auto &[name, doubled, mineable]: SLABS) {
            registry.add(name, {VERTICAL_HALF}, mineable, Slab{doubled}, Waterloggable{});
            registry.add(doubled, {VERTICAL_HALF}, mineable, Loot{.item = name, .count = 2});
        }
        registry.add("minecraft:oak_stairs", STAIRS, Mineable{2.f, ToolKind::AXE}, Stairs{}, Waterloggable{});
        registry.add("minecraft:spruce_stairs", STAIRS, Mineable{2.f, ToolKind::AXE}, Stairs{}, Waterloggable{});
        registry.add("minecraft:birch_stairs", STAIRS, Mineable{2.f, ToolKind::AXE}, Stairs{}, Waterloggable{});
        registry.add("minecraft:jungle_stairs", STAIRS, Mineable{2.f, ToolKind::AXE}, Stairs{}, Waterloggable{});
        registry.add("minecraft:acacia_stairs", STAIRS, Mineable{2.f, ToolKind::AXE}, Stairs{}, Waterloggable{});
        registry.add("minecraft:dark_oak_stairs", STAIRS, Mineable{2.f, ToolKind::AXE}, Stairs{}, Waterloggable{});
        registry.add("minecraft:mangrove_stairs", STAIRS, Mineable{2.f, ToolKind::AXE}, Stairs{}, Waterloggable{});
        registry.add("minecraft:poplar_stairs", STAIRS, Mineable{2.f, ToolKind::AXE}, Stairs{}, Waterloggable{});
        registry.add("minecraft:cherry_stairs", STAIRS, Mineable{2.f, ToolKind::AXE}, Stairs{}, Waterloggable{});
        registry.add("minecraft:pale_oak_stairs", STAIRS, Mineable{2.f, ToolKind::AXE}, Stairs{}, Waterloggable{});
        registry.add("minecraft:bamboo_stairs", STAIRS, Mineable{2.f, ToolKind::AXE}, Stairs{}, Waterloggable{});
        registry.add("minecraft:bamboo_mosaic_stairs", STAIRS, Mineable{2.f, ToolKind::AXE}, Stairs{}, Waterloggable{});
        registry.add("minecraft:crimson_stairs", STAIRS, Mineable{2.f, ToolKind::AXE}, Stairs{}, Waterloggable{});
        registry.add("minecraft:warped_stairs", STAIRS, Mineable{2.f, ToolKind::AXE}, Stairs{}, Waterloggable{});
        // stone_stairs це сходинки з бруківки, а з каменю normal_stone_stairs
        registry.add("minecraft:stone_stairs", STAIRS, Mineable{2.f, ToolKind::PICKAXE, ToolTier::WOOD}, Stairs{},
                     Waterloggable{});
        registry.add("minecraft:normal_stone_stairs", STAIRS, Mineable{1.5f, ToolKind::PICKAXE, ToolTier::WOOD},
                     Stairs{}, Waterloggable{});
        registry.add("minecraft:mossy_cobblestone_stairs", STAIRS, Mineable{2.f, ToolKind::PICKAXE, ToolTier::WOOD},
                     Stairs{}, Waterloggable{});
        registry.add("minecraft:stone_brick_stairs", STAIRS, Mineable{1.5f, ToolKind::PICKAXE, ToolTier::WOOD},
                     Stairs{}, Waterloggable{});
        registry.add("minecraft:brick_stairs", STAIRS, Mineable{2.f, ToolKind::PICKAXE, ToolTier::WOOD}, Stairs{},
                     Waterloggable{});
        registry.add("minecraft:sandstone_stairs", STAIRS, Mineable{0.8f, ToolKind::PICKAXE, ToolTier::WOOD}, Stairs{},
                     Waterloggable{});
        registry.add("minecraft:cobbled_deepslate_stairs", STAIRS, Mineable{3.5f, ToolKind::PICKAXE, ToolTier::WOOD},
                     Stairs{}, Waterloggable{});
        for (const auto &[name, hardness, tool, tier]: STAIRS_KINDS) {
            registry.add(name, STAIRS, Mineable{hardness, tool, tier}, Stairs{}, Waterloggable{});
        }
        for (const std::string_view name: WOOL_STAIRS) {
            registry.add(name, STAIRS, Mineable{0.8f}, Stairs{}, Waterloggable{});
        }
        for (const std::string_view name: CONCRETE_STAIRS) {
            registry.add(name, STAIRS, Mineable{1.8f, ToolKind::PICKAXE, ToolTier::WOOD}, Stairs{}, Waterloggable{});
        }


        registry.add("minecraft:wheat", {GROWTH}, Mineable{0.f}, Collision{false}, RandomTicks{},
                     Crop{"minecraft:wheat_seeds"}, NeedsGround{});

        registry.add("minecraft:short_grass", Mineable{0.f}, Collision{false}, Replaceable{}, NeedsGround{},
                     Loot{"minecraft:wheat_seeds", 0.125f});

        registry.add("minecraft:air", Collision{false}, Replaceable{});
        registry.add("minecraft:water", {LIQUID_DEPTH}, Collision{false}, Replaceable{}, Liquid{});
        registry.add("minecraft:flowing_water", {LIQUID_DEPTH}, Collision{false}, Replaceable{}, Liquid{});
        registry.add("minecraft:bedrock", {INFINIBURN_BIT});

        registry.add("minecraft:grass_block", Mineable{0.6f, ToolKind::SHOVEL}, Loot{"minecraft:dirt"}, Soil{});
        registry.add("minecraft:grass_path", Mineable{0.65f, ToolKind::SHOVEL}, Loot{"minecraft:dirt"});
        registry.add("minecraft:farmland", {MOISTURIZED_AMOUNT}, Mineable{0.6f, ToolKind::SHOVEL},
                     Loot{"minecraft:dirt"},
                     RandomTicks{}, Farmland{}, Soil{});
        registry.add("minecraft:dirt", Mineable{0.5f, ToolKind::SHOVEL}, Soil{});
        registry.add("minecraft:sand", Mineable{0.5f, ToolKind::SHOVEL});
        registry.add("minecraft:gravel", Mineable{0.6f, ToolKind::SHOVEL}, RareLoot{"minecraft:flint", 0.1f});
        registry.add("minecraft:portal", {PORTAL_AXIS}, Collision{false}, Portal{}, Glows{11});
        registry.add("minecraft:coarse_dirt", Mineable{0.5f, ToolKind::SHOVEL}, Soil{});
        registry.add("minecraft:podzol", Mineable{0.5f, ToolKind::SHOVEL}, Loot{"minecraft:dirt"}, Soil{});
        registry.add("minecraft:mycelium", Mineable{0.6f, ToolKind::SHOVEL}, Loot{"minecraft:dirt"}, Soil{});
        registry.add("minecraft:red_sand", Mineable{0.5f, ToolKind::SHOVEL});
        registry.add("minecraft:clay", Mineable{0.6f, ToolKind::SHOVEL}, Loot{"minecraft:clay_ball"});
        registry.add("minecraft:stone", Mineable{1.5f, ToolKind::PICKAXE, ToolTier::WOOD},
                     Loot{"minecraft:cobblestone"});
        registry.add("minecraft:deepslate", {PILLAR_AXIS}, Mineable{3.f, ToolKind::PICKAXE, ToolTier::WOOD}, Pillar{},
                     Loot{"minecraft:cobbled_deepslate"});
        registry.add("minecraft:cobbled_deepslate", Mineable{3.5f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:sandstone", Mineable{0.8f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:hardened_clay", Mineable{1.25f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:snow", Mineable{0.2f, ToolKind::SHOVEL, ToolTier::WOOD}, Loot{"minecraft:snowball"});
        registry.add("minecraft:obsidian", Mineable{35.f, ToolKind::PICKAXE, ToolTier::DIAMOND});
        registry.add("minecraft:netherrack", Mineable{0.4f, ToolKind::PICKAXE, ToolTier::WOOD});

        for (const auto name: LOGS) {
            registry.add(name, {PILLAR_AXIS}, Mineable{2.f, ToolKind::AXE}, Pillar{});
        }
        registry.add("minecraft:coal_ore", Mineable{3.f, ToolKind::PICKAXE, ToolTier::WOOD}, Loot{"minecraft:coal"});
        registry.add("minecraft:iron_ore", Mineable{3.f, ToolKind::PICKAXE, ToolTier::STONE},
                     Loot{"minecraft:raw_iron"});
        registry.add("minecraft:gold_ore", Mineable{3.f, ToolKind::PICKAXE, ToolTier::IRON},
                     Loot{"minecraft:raw_gold"});
        registry.add("minecraft:diamond_ore", Mineable{3.f, ToolKind::PICKAXE, ToolTier::IRON},
                     Loot{"minecraft:diamond"});
        registry.add("minecraft:deepslate_coal_ore", Mineable{4.5f, ToolKind::PICKAXE, ToolTier::WOOD},
                     Loot{"minecraft:coal"});
        registry.add("minecraft:deepslate_iron_ore", Mineable{4.5f, ToolKind::PICKAXE, ToolTier::STONE},
                     Loot{"minecraft:raw_iron"});
        registry.add("minecraft:deepslate_gold_ore", Mineable{4.5f, ToolKind::PICKAXE, ToolTier::IRON},
                     Loot{"minecraft:raw_gold"});
        registry.add("minecraft:deepslate_diamond_ore", Mineable{4.5f, ToolKind::PICKAXE, ToolTier::IRON},
                     Loot{"minecraft:diamond"});
        for (const auto &[name, sapling, chance]: LEAVES_KINDS) {
            registry.add(name, LEAVES, Mineable{0.2f, ToolKind::HOE}, Loot{sapling, chance}, Leaves{}, Waterloggable{});
        }
        for (const auto name: SAPLINGS) {
            registry.add(name, {AGE_BIT}, Mineable{0.f}, Collision{false}, NeedsGround{}, NeedsSoil{});
        }
        registry.add("minecraft:mangrove_propagule", {HANGING, PROPAGULE_STAGE}, Mineable{0.f}, Collision{false},
                     NeedsGround{}, NeedsSoil{}, Waterloggable{});
        registry.add("minecraft:crimson_fungus", Mineable{0.f}, Collision{false}, NeedsGround{}, NeedsSoil{});
        registry.add("minecraft:warped_fungus", Mineable{0.f}, Collision{false}, NeedsGround{}, NeedsSoil{});
        registry.add("minecraft:azalea", Mineable{0.f}, NeedsGround{}, NeedsSoil{});
        registry.add("minecraft:flowering_azalea", Mineable{0.f}, NeedsGround{}, NeedsSoil{});
        registry.add("minecraft:mangrove_roots", Mineable{0.7f, ToolKind::AXE}, Waterloggable{});
        registry.add("minecraft:muddy_mangrove_roots", {PILLAR_AXIS}, Mineable{0.7f, ToolKind::SHOVEL}, Pillar{},
                     Soil{});
        registry.add("minecraft:nether_wart_block", Mineable{1.f, ToolKind::HOE});
        registry.add("minecraft:warped_wart_block", Mineable{1.f, ToolKind::HOE});
        registry.add("minecraft:oak_planks", Mineable{2.f, ToolKind::AXE});
        registry.add("minecraft:birch_planks", Mineable{2.f, ToolKind::AXE});
        registry.add("minecraft:spruce_planks", Mineable{2.f, ToolKind::AXE});
        registry.add("minecraft:jungle_planks", Mineable{2.f, ToolKind::AXE});
        registry.add("minecraft:acacia_planks", Mineable{2.f, ToolKind::AXE});
        registry.add("minecraft:dark_oak_planks", Mineable{2.f, ToolKind::AXE});
        registry.add("minecraft:bookshelf", Mineable{1.5f, ToolKind::AXE}, Loot{"minecraft:book"});
        registry.add("minecraft:chest", {CARDINAL_DIRECTION}, Mineable{2.5f, ToolKind::AXE}, Holds{27}, FacesPlayer{},
                     OpensWindow{WindowType::CHEST}, Pairs{}, Waterloggable{});
        // предмета й редагування ще немає, тому не випадає нічого; текст пишуть генератори
        registry.add("minecraft:standing_sign", {GROUND_SIGN_DIRECTION}, Mineable{1.f, ToolKind::AXE}, Loot{},
                     Collision{false}, HoldsText{}, Waterloggable{});
        registry.add("minecraft:bed", {DIRECTION, HEAD_PIECE_BIT, OCCUPIED_BIT}, Mineable{0.2f}, Bed{}, Transparent{});
        registry.add("minecraft:crafting_table", Mineable{2.5f, ToolKind::AXE}, OpensWindow{WindowType::WORKBENCH});

        registry.add(
            "minecraft:ender_chest",
       {CARDINAL_DIRECTION},
                Mineable{22.5f, ToolKind::PICKAXE, ToolTier::WOOD},
                Loot{.item = "minecraft:obsidian", .count = 8},
                HoldsPersonal{},
                FacesPlayer{},
                OpensWindow{WindowType::CHEST},
                Waterloggable{},
                Transparent{},
                Glows{7}
        );

        registry.add("minecraft:frame", {FACING_DIRECTION, ITEM_FRAME_MAP_BIT, ITEM_FRAME_PHOTO_BIT}, Mineable{0.25f},
                     Collision{false}, Displays{}, Waterloggable{});
        for (const auto name: {"minecraft:torch", "minecraft:soul_torch", "minecraft:copper_torch"}) {
            registry.add(name, {TORCH_FACING_DIRECTION}, Mineable{0.f}, Collision{false}, Torch{},
                         Glows{name == std::string_view{"minecraft:soul_torch"} ? 10 : 14});
        }
        // піч: розпалена це окремий блок, предмета в неї немає
        constexpr Smelter FURNACE{.cold = "minecraft:furnace", .hot = "minecraft:lit_furnace"};
        constexpr Mineable FURNACE_STONE{3.5f, ToolKind::PICKAXE, ToolTier::WOOD};

        registry.add(FURNACE.cold, {CARDINAL_DIRECTION}, FURNACE_STONE, FURNACE, FacesPlayer{},
                     OpensWindow{WindowType::FURNACE});
        registry.add(FURNACE.hot, {CARDINAL_DIRECTION}, FURNACE_STONE, FURNACE, FacesPlayer{},
                     OpensWindow{WindowType::FURNACE}, Loot{FURNACE.cold}, Glows{13});


        registry.add("minecraft:wooden_door", DOOR, Mineable{3.f, ToolKind::AXE}, Opens{}, Door{});
        registry.add("minecraft:spruce_door", DOOR, Mineable{3.f, ToolKind::AXE}, Opens{}, Door{});
        registry.add("minecraft:birch_door", DOOR, Mineable{3.f, ToolKind::AXE}, Opens{}, Door{});
        registry.add("minecraft:jungle_door", DOOR, Mineable{3.f, ToolKind::AXE}, Opens{}, Door{});
        registry.add("minecraft:acacia_door", DOOR, Mineable{3.f, ToolKind::AXE}, Opens{}, Door{});
        registry.add("minecraft:dark_oak_door", DOOR, Mineable{3.f, ToolKind::AXE}, Opens{}, Door{});
        registry.add("minecraft:mangrove_door", DOOR, Mineable{3.f, ToolKind::AXE}, Opens{}, Door{});
        registry.add("minecraft:poplar_door", DOOR, Mineable{3.f, ToolKind::AXE}, Opens{}, Door{});
        registry.add("minecraft:cherry_door", DOOR, Mineable{3.f, ToolKind::AXE}, Opens{}, Door{});
        registry.add("minecraft:pale_oak_door", DOOR, Mineable{3.f, ToolKind::AXE}, Opens{}, Door{});
        registry.add("minecraft:bamboo_door", DOOR, Mineable{3.f, ToolKind::AXE}, Opens{}, Door{});
        registry.add("minecraft:crimson_door", DOOR, Mineable{3.f, ToolKind::AXE}, Opens{}, Door{});
        registry.add("minecraft:warped_door", DOOR, Mineable{3.f, ToolKind::AXE}, Opens{}, Door{});
        registry.add("minecraft:copper_door", DOOR, Mineable{3.f, ToolKind::PICKAXE}, Opens{}, Door{});
        registry.add("minecraft:exposed_copper_door", DOOR, Mineable{3.f, ToolKind::PICKAXE}, Opens{}, Door{});
        registry.add("minecraft:weathered_copper_door", DOOR, Mineable{3.f, ToolKind::PICKAXE}, Opens{}, Door{});
        registry.add("minecraft:oxidized_copper_door", DOOR, Mineable{3.f, ToolKind::PICKAXE}, Opens{}, Door{});
        registry.add("minecraft:waxed_copper_door", DOOR, Mineable{3.f, ToolKind::PICKAXE}, Opens{}, Door{});
        registry.add("minecraft:waxed_exposed_copper_door", DOOR, Mineable{3.f, ToolKind::PICKAXE}, Opens{}, Door{});
        registry.add("minecraft:waxed_weathered_copper_door", DOOR, Mineable{3.f, ToolKind::PICKAXE}, Opens{}, Door{});
        registry.add("minecraft:waxed_oxidized_copper_door", DOOR, Mineable{3.f, ToolKind::PICKAXE}, Opens{}, Door{});
        // без Opens: залізні відкриває лише редстоун
        registry.add("minecraft:iron_door", DOOR, Mineable{5.f, ToolKind::PICKAXE}, Door{});

        for (const auto name: FENCES) {
            registry.add(name, FENCE, Mineable{2.f, ToolKind::AXE}, Fence{}, Waterloggable{});
        }
        for (const auto name: FENCE_GATES) {
            registry.add(name, FENCE_GATE, Mineable{2.f, ToolKind::AXE}, Opens{}, FenceGate{}, Waterloggable{});
        }
        for (const auto &[name, hardness, tool]: WALL_KINDS) {
            registry.add(name, WALL, Mineable{hardness, tool, ToolTier::WOOD}, Wall{}, Waterloggable{});
        }

        registry.add("minecraft:trapdoor", TRAPDOOR, Mineable{3.f, ToolKind::AXE}, Opens{}, Trapdoor{});
        registry.add("minecraft:spruce_trapdoor", TRAPDOOR, Mineable{3.f, ToolKind::AXE}, Opens{}, Trapdoor{});
        registry.add("minecraft:birch_trapdoor", TRAPDOOR, Mineable{3.f, ToolKind::AXE}, Opens{}, Trapdoor{});
        registry.add("minecraft:jungle_trapdoor", TRAPDOOR, Mineable{3.f, ToolKind::AXE}, Opens{}, Trapdoor{});
        registry.add("minecraft:acacia_trapdoor", TRAPDOOR, Mineable{3.f, ToolKind::AXE}, Opens{}, Trapdoor{});
        registry.add("minecraft:dark_oak_trapdoor", TRAPDOOR, Mineable{3.f, ToolKind::AXE}, Opens{}, Trapdoor{});
        registry.add("minecraft:mangrove_trapdoor", TRAPDOOR, Mineable{3.f, ToolKind::AXE}, Opens{}, Trapdoor{});
        registry.add("minecraft:poplar_trapdoor", TRAPDOOR, Mineable{3.f, ToolKind::AXE}, Opens{}, Trapdoor{});
        registry.add("minecraft:cherry_trapdoor", TRAPDOOR, Mineable{3.f, ToolKind::AXE}, Opens{}, Trapdoor{});
        registry.add("minecraft:pale_oak_trapdoor", TRAPDOOR, Mineable{3.f, ToolKind::AXE}, Opens{}, Trapdoor{});
        registry.add("minecraft:bamboo_trapdoor", TRAPDOOR, Mineable{3.f, ToolKind::AXE}, Opens{}, Trapdoor{});
        registry.add("minecraft:crimson_trapdoor", TRAPDOOR, Mineable{3.f, ToolKind::AXE}, Opens{}, Trapdoor{});
        registry.add("minecraft:warped_trapdoor", TRAPDOOR, Mineable{3.f, ToolKind::AXE}, Opens{}, Trapdoor{});
        // теж відкриваються рукою, але добути можна лише кайлом
        registry.add("minecraft:copper_trapdoor", TRAPDOOR, Mineable{3.f, ToolKind::PICKAXE, ToolTier::STONE}, Opens{},
                     Trapdoor{});
        registry.add("minecraft:exposed_copper_trapdoor", TRAPDOOR, Mineable{3.f, ToolKind::PICKAXE, ToolTier::STONE},
                     Opens{}, Trapdoor{});
        registry.add("minecraft:weathered_copper_trapdoor", TRAPDOOR, Mineable{3.f, ToolKind::PICKAXE, ToolTier::STONE},
                     Opens{}, Trapdoor{});
        registry.add("minecraft:oxidized_copper_trapdoor", TRAPDOOR, Mineable{3.f, ToolKind::PICKAXE, ToolTier::STONE},
                     Opens{}, Trapdoor{});
        registry.add("minecraft:waxed_copper_trapdoor", TRAPDOOR, Mineable{3.f, ToolKind::PICKAXE, ToolTier::STONE},
                     Opens{}, Trapdoor{});
        registry.add("minecraft:waxed_exposed_copper_trapdoor", TRAPDOOR,
                     Mineable{3.f, ToolKind::PICKAXE, ToolTier::STONE}, Opens{}, Trapdoor{});
        registry.add("minecraft:waxed_weathered_copper_trapdoor", TRAPDOOR,
                     Mineable{3.f, ToolKind::PICKAXE, ToolTier::STONE}, Opens{}, Trapdoor{});
        registry.add("minecraft:waxed_oxidized_copper_trapdoor", TRAPDOOR,
                     Mineable{3.f, ToolKind::PICKAXE, ToolTier::STONE}, Opens{}, Trapdoor{});
        // залізний теж без Opens
        registry.add("minecraft:iron_trapdoor", TRAPDOOR, Mineable{5.f, ToolKind::PICKAXE, ToolTier::WOOD}, Trapdoor{});

        registry.add("minecraft:cobblestone", Mineable{2.f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:mossy_cobblestone", Mineable{2.f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:stone_bricks", Mineable{1.5f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:smooth_stone", Mineable{2.f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:brick_block", Mineable{2.f, ToolKind::PICKAXE, ToolTier::WOOD});


        registry.add("minecraft:glass_pane", FENCE, Mineable{0.3f}, Loot{}, Pane{}, Waterloggable{});
        registry.add("minecraft:tinted_glass", Mineable{0.3f});  // випадає сама і не пропускає світла
        for (const auto& [block, pane] : STAINED_GLASS) {
            registry.add(block, Mineable{0.3f}, Loot{}, Transparent{});
            registry.add(pane, FENCE, Mineable{0.3f}, Loot{}, Pane{}, Waterloggable{});
        }

        registry.add("minecraft:glass", Mineable{0.3f}, Loot{}, Transparent{});
        registry.add("minecraft:white_wool", Mineable{0.8f});
        registry.add("minecraft:red_wool", Mineable{0.8f});
        registry.add("minecraft:blue_wool", Mineable{0.8f});
        registry.add("minecraft:iron_block", Mineable{5.f, ToolKind::PICKAXE, ToolTier::STONE});
        registry.add("minecraft:gold_block", Mineable{3.f, ToolKind::PICKAXE, ToolTier::IRON});
        registry.add("minecraft:diamond_block", Mineable{5.f, ToolKind::PICKAXE, ToolTier::IRON});
        registry.add("minecraft:glowstone", Mineable{0.3f}, Loot{"minecraft:glowstone_dust"}, Glows{15});
        registry.add("minecraft:sea_lantern", Mineable{0.3f}, Loot{"minecraft:prismarine_crystals"}, Glows{15});

        // матеріали полублоків
        registry.add("minecraft:mangrove_planks", Mineable{2.f, ToolKind::AXE});
        registry.add("minecraft:poplar_planks", Mineable{2.f, ToolKind::AXE});
        registry.add("minecraft:cherry_planks", Mineable{2.f, ToolKind::AXE});
        registry.add("minecraft:pale_oak_planks", Mineable{2.f, ToolKind::AXE});
        registry.add("minecraft:bamboo_planks", Mineable{2.f, ToolKind::AXE});
        registry.add("minecraft:bamboo_mosaic", Mineable{2.f, ToolKind::AXE});
        registry.add("minecraft:mossy_stone_bricks", Mineable{1.5f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:cut_sandstone", Mineable{0.8f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:smooth_sandstone", Mineable{2.f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:red_sandstone", Mineable{0.8f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:cut_red_sandstone", Mineable{0.8f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:smooth_red_sandstone", Mineable{2.f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:granite", Mineable{1.5f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:polished_granite", Mineable{1.5f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:diorite", Mineable{1.5f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:polished_diorite", Mineable{1.5f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:andesite", Mineable{1.5f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:polished_andesite", Mineable{1.5f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:nether_brick", Mineable{2.f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:red_nether_brick", Mineable{2.f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:end_bricks", Mineable{3.f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:quartz_block", {PILLAR_AXIS}, Mineable{0.8f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:smooth_quartz", {PILLAR_AXIS}, Mineable{2.f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:purpur_block", {PILLAR_AXIS}, Mineable{1.5f, ToolKind::PICKAXE, ToolTier::WOOD});

        constexpr const char* CHAINS[]{
            "minecraft:iron_chain",
            "minecraft:copper_chain",
            "minecraft:exposed_copper_chain",
            "minecraft:weathered_copper_chain",
            "minecraft:oxidized_copper_chain",
            "minecraft:waxed_copper_chain",
            "minecraft:waxed_exposed_copper_chain",
            "minecraft:waxed_weathered_copper_chain",
            "minecraft:waxed_oxidized_copper_chain",
        };
        for (const auto chain : CHAINS) {
            registry.add(chain, {PILLAR_AXIS}, Mineable{5.f, ToolKind::PICKAXE, ToolTier::WOOD}, Pillar{});
        }
        registry.add("minecraft:prismarine", Mineable{1.5f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:dark_prismarine", Mineable{1.5f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:prismarine_bricks", Mineable{1.5f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:crimson_planks", Mineable{2.f, ToolKind::AXE});
        registry.add("minecraft:warped_planks", Mineable{2.f, ToolKind::AXE});
        registry.add("minecraft:blackstone", Mineable{1.5f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:polished_blackstone", Mineable{2.f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:polished_blackstone_bricks", Mineable{1.5f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:polished_deepslate", Mineable{3.5f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:deepslate_tiles", Mineable{3.5f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:deepslate_bricks", Mineable{3.5f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:tuff", Mineable{1.5f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:polished_tuff", Mineable{1.5f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:tuff_bricks", Mineable{1.5f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:cinnabar", Mineable{1.5f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:polished_cinnabar", Mineable{1.5f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:cinnabar_bricks", Mineable{1.5f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:sulfur", Mineable{1.5f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:polished_sulfur", Mineable{1.5f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:sulfur_bricks", Mineable{1.5f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:calcite", Mineable{0.75f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:polished_calcite", Mineable{0.75f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:polished_calcite_bricks", Mineable{0.75f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:mud_bricks", Mineable{1.5f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:packed_ice_bricks", Mineable{0.5f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:snow_bricks", Mineable{0.5f, ToolKind::SHOVEL, ToolTier::WOOD});
        registry.add("minecraft:resin_bricks", Mineable{1.5f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:cut_copper", Mineable{3.f, ToolKind::PICKAXE, ToolTier::STONE});
        registry.add("minecraft:exposed_cut_copper", Mineable{3.f, ToolKind::PICKAXE, ToolTier::STONE});
        registry.add("minecraft:weathered_cut_copper", Mineable{3.f, ToolKind::PICKAXE, ToolTier::STONE});
        registry.add("minecraft:oxidized_cut_copper", Mineable{3.f, ToolKind::PICKAXE, ToolTier::STONE});
        registry.add("minecraft:waxed_cut_copper", Mineable{3.f, ToolKind::PICKAXE, ToolTier::STONE});
        registry.add("minecraft:waxed_exposed_cut_copper", Mineable{3.f, ToolKind::PICKAXE, ToolTier::STONE});
        registry.add("minecraft:waxed_weathered_cut_copper", Mineable{3.f, ToolKind::PICKAXE, ToolTier::STONE});
        registry.add("minecraft:waxed_oxidized_cut_copper", Mineable{3.f, ToolKind::PICKAXE, ToolTier::STONE});
        registry.add("minecraft:light_gray_wool", Mineable{0.8f});
        registry.add("minecraft:gray_wool", Mineable{0.8f});
        registry.add("minecraft:black_wool", Mineable{0.8f});
        registry.add("minecraft:brown_wool", Mineable{0.8f});
        registry.add("minecraft:orange_wool", Mineable{0.8f});
        registry.add("minecraft:yellow_wool", Mineable{0.8f});
        registry.add("minecraft:lime_wool", Mineable{0.8f});
        registry.add("minecraft:green_wool", Mineable{0.8f});
        registry.add("minecraft:cyan_wool", Mineable{0.8f});
        registry.add("minecraft:light_blue_wool", Mineable{0.8f});
        registry.add("minecraft:purple_wool", Mineable{0.8f});
        registry.add("minecraft:magenta_wool", Mineable{0.8f});
        registry.add("minecraft:pink_wool", Mineable{0.8f});
        registry.add("minecraft:white_concrete", Mineable{1.8f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:light_gray_concrete", Mineable{1.8f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:gray_concrete", Mineable{1.8f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:black_concrete", Mineable{1.8f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:brown_concrete", Mineable{1.8f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:red_concrete", Mineable{1.8f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:orange_concrete", Mineable{1.8f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:yellow_concrete", Mineable{1.8f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:lime_concrete", Mineable{1.8f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:green_concrete", Mineable{1.8f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:cyan_concrete", Mineable{1.8f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:light_blue_concrete", Mineable{1.8f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:blue_concrete", Mineable{1.8f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:purple_concrete", Mineable{1.8f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:magenta_concrete", Mineable{1.8f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:pink_concrete", Mineable{1.8f, ToolKind::PICKAXE, ToolTier::WOOD});
        registry.add("minecraft:white_concrete_powder", Mineable{0.5f, ToolKind::SHOVEL}, Hardens{"minecraft:white_concrete"});
        registry.add("minecraft:light_gray_concrete_powder", Mineable{0.5f, ToolKind::SHOVEL}, Hardens{"minecraft:light_gray_concrete"});
        registry.add("minecraft:gray_concrete_powder", Mineable{0.5f, ToolKind::SHOVEL}, Hardens{"minecraft:gray_concrete"});
        registry.add("minecraft:black_concrete_powder", Mineable{0.5f, ToolKind::SHOVEL}, Hardens{"minecraft:black_concrete"});
        registry.add("minecraft:brown_concrete_powder", Mineable{0.5f, ToolKind::SHOVEL}, Hardens{"minecraft:brown_concrete"});
        registry.add("minecraft:red_concrete_powder", Mineable{0.5f, ToolKind::SHOVEL}, Hardens{"minecraft:red_concrete"});
        registry.add("minecraft:orange_concrete_powder", Mineable{0.5f, ToolKind::SHOVEL}, Hardens{"minecraft:orange_concrete"});
        registry.add("minecraft:yellow_concrete_powder", Mineable{0.5f, ToolKind::SHOVEL}, Hardens{"minecraft:yellow_concrete"});
        registry.add("minecraft:lime_concrete_powder", Mineable{0.5f, ToolKind::SHOVEL}, Hardens{"minecraft:lime_concrete"});
        registry.add("minecraft:green_concrete_powder", Mineable{0.5f, ToolKind::SHOVEL}, Hardens{"minecraft:green_concrete"});
        registry.add("minecraft:cyan_concrete_powder", Mineable{0.5f, ToolKind::SHOVEL}, Hardens{"minecraft:cyan_concrete"});
        registry.add("minecraft:light_blue_concrete_powder", Mineable{0.5f, ToolKind::SHOVEL}, Hardens{"minecraft:light_blue_concrete"});
        registry.add("minecraft:blue_concrete_powder", Mineable{0.5f, ToolKind::SHOVEL}, Hardens{"minecraft:blue_concrete"});
        registry.add("minecraft:purple_concrete_powder", Mineable{0.5f, ToolKind::SHOVEL}, Hardens{"minecraft:purple_concrete"});
        registry.add("minecraft:magenta_concrete_powder", Mineable{0.5f, ToolKind::SHOVEL}, Hardens{"minecraft:magenta_concrete"});
        registry.add("minecraft:pink_concrete_powder", Mineable{0.5f, ToolKind::SHOVEL}, Hardens{"minecraft:pink_concrete"});
        return registry;
    }
} // namespace gc::world
