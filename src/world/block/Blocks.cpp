#include "Blocks.hpp"

#include <initializer_list>
#include <string_view>

#include "BlockRegistry.hpp"

namespace gc::world {
    namespace {
        // Властивості блоків. Перше значення кожної стоїть у стані, який ставить предмет
        constexpr auto CARDINAL_DIRECTION = words("minecraft:cardinal_direction", {"south", "west", "north", "east"});
        constexpr auto DIRECTION = number("direction", 3);
        constexpr auto DOOR_HINGE_BIT = flag("door_hinge_bit");
        constexpr auto FACING_DIRECTION = number("facing_direction", 5);
        constexpr auto GROUND_SIGN_DIRECTION = number("ground_sign_direction", 15);
        constexpr auto INFINIBURN_BIT = flag("infiniburn_bit");
        constexpr auto ITEM_FRAME_MAP_BIT = flag("item_frame_map_bit");
        constexpr auto ITEM_FRAME_PHOTO_BIT = flag("item_frame_photo_bit");
        constexpr auto LIQUID_DEPTH = number("liquid_depth", 15);
        constexpr auto OPEN_BIT = flag("open_bit");
        constexpr auto PERSISTENT_BIT = flag("persistent_bit");
        constexpr auto PILLAR_AXIS = words("pillar_axis", {"y", "x", "z"});
        constexpr auto UPDATE_BIT = flag("update_bit");
        constexpr auto UPPER_BLOCK_BIT = flag("upper_block_bit");
        constexpr auto UPSIDE_DOWN_BIT = flag("upside_down_bit");
        constexpr auto WEIRDO_DIRECTION = number("weirdo_direction", 3);
        constexpr auto MOISTURIZED_AMOUNT = number("moisturized_amount", 7);
        constexpr auto CORNER =
                words("minecraft:corner", {"none", "inner_left", "inner_right", "outer_left", "outer_right"});
        constexpr auto GROWTH = number("growth", 7);


        // двері й люки всіх видів мають однакові властивості
        constexpr std::initializer_list<BlockProperty> DOOR{
            DOOR_HINGE_BIT, CARDINAL_DIRECTION, OPEN_BIT,
            UPPER_BLOCK_BIT
        };
        constexpr std::initializer_list<BlockProperty> LEAVES{PERSISTENT_BIT, UPDATE_BIT};
        constexpr std::initializer_list<BlockProperty> TRAPDOOR{DIRECTION, OPEN_BIT, UPSIDE_DOWN_BIT};
        constexpr std::initializer_list<BlockProperty> STAIRS{CORNER, UPSIDE_DOWN_BIT, WEIRDO_DIRECTION};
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
    } // namespace

    // Решта ванільних блоків з їхніми властивостями чекає в data/blocks.json
    BlockRegistry vanillaBlocks() {
        BlockRegistry registry;


        registry.add("minecraft:oak_stairs", STAIRS, Mineable{2.f, ToolKind::AXE}, Stairs{}, Waterloggable{});
        registry.add("minecraft:spruce_stairs", STAIRS, Mineable{2.f, ToolKind::AXE}, Stairs{}, Waterloggable{});
        registry.add("minecraft:birch_stairs", STAIRS, Mineable{2.f, ToolKind::AXE}, Stairs{}, Waterloggable{});
        registry.add("minecraft:jungle_stairs", STAIRS, Mineable{2.f, ToolKind::AXE}, Stairs{}, Waterloggable{});
        registry.add("minecraft:acacia_stairs", STAIRS, Mineable{2.f, ToolKind::AXE}, Stairs{}, Waterloggable{});
        registry.add("minecraft:dark_oak_stairs", STAIRS, Mineable{2.f, ToolKind::AXE}, Stairs{}, Waterloggable{});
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



        registry.add("minecraft:wheat", {GROWTH}, Mineable{0.f}, Collision{false}, RandomTicks{},
                     Crop{"minecraft:wheat_seeds"}, NeedsGround{});

        registry.add("minecraft:short_grass", Mineable{0.f}, Collision{false}, Replaceable{}, NeedsGround{},
                     Loot{"minecraft:wheat_seeds", 0.125f});

        registry.add("minecraft:air", Collision{false}, Replaceable{});
        registry.add("minecraft:water", {LIQUID_DEPTH}, Collision{false}, Replaceable{}, Liquid{});
        registry.add("minecraft:flowing_water", {LIQUID_DEPTH}, Collision{false}, Replaceable{}, Liquid{});
        registry.add("minecraft:bedrock", {INFINIBURN_BIT});

        registry.add("minecraft:grass_block", Mineable{0.6f, ToolKind::SHOVEL}, Loot{"minecraft:dirt"});
        registry.add("minecraft:grass_path", Mineable{0.65f, ToolKind::SHOVEL}, Loot{"minecraft:dirt"});
        registry.add("minecraft:farmland", {MOISTURIZED_AMOUNT}, Mineable{0.6f, ToolKind::SHOVEL}, Loot{"minecraft:dirt"},
                     RandomTicks{}, Farmland{});
        registry.add("minecraft:dirt", Mineable{0.5f, ToolKind::SHOVEL});
        registry.add("minecraft:sand", Mineable{0.5f, ToolKind::SHOVEL});
        registry.add("minecraft:gravel", Mineable{0.6f, ToolKind::SHOVEL});
        registry.add("minecraft:coarse_dirt", Mineable{0.5f, ToolKind::SHOVEL});
        registry.add("minecraft:podzol", Mineable{0.5f, ToolKind::SHOVEL}, Loot{"minecraft:dirt"});
        registry.add("minecraft:mycelium", Mineable{0.6f, ToolKind::SHOVEL}, Loot{"minecraft:dirt"});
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
        registry.add("minecraft:iron_ore", Mineable{3.f, ToolKind::PICKAXE, ToolTier::STONE}, Loot{"minecraft:raw_iron"});
        registry.add("minecraft:gold_ore", Mineable{3.f, ToolKind::PICKAXE, ToolTier::IRON}, Loot{"minecraft:raw_gold"});
        registry.add("minecraft:diamond_ore", Mineable{3.f, ToolKind::PICKAXE, ToolTier::IRON}, Loot{"minecraft:diamond"});
        registry.add("minecraft:deepslate_coal_ore", Mineable{4.5f, ToolKind::PICKAXE, ToolTier::WOOD},
                     Loot{"minecraft:coal"});
        registry.add("minecraft:deepslate_iron_ore", Mineable{4.5f, ToolKind::PICKAXE, ToolTier::STONE},
                     Loot{"minecraft:raw_iron"});
        registry.add("minecraft:deepslate_gold_ore", Mineable{4.5f, ToolKind::PICKAXE, ToolTier::IRON},
                     Loot{"minecraft:raw_gold"});
        registry.add("minecraft:deepslate_diamond_ore", Mineable{4.5f, ToolKind::PICKAXE, ToolTier::IRON},
                     Loot{"minecraft:diamond"});
        registry.add("minecraft:oak_leaves", LEAVES, Mineable{0.2f, ToolKind::HOE}, Loot{}, Waterloggable{});
        registry.add("minecraft:birch_leaves", LEAVES, Mineable{0.2f, ToolKind::HOE}, Loot{}, Waterloggable{});
        registry.add("minecraft:spruce_leaves", LEAVES, Mineable{0.2f, ToolKind::HOE}, Loot{}, Waterloggable{});
        registry.add("minecraft:jungle_leaves", LEAVES, Mineable{0.2f, ToolKind::HOE}, Loot{}, Waterloggable{});
        registry.add("minecraft:acacia_leaves", LEAVES, Mineable{0.2f, ToolKind::HOE}, Loot{}, Waterloggable{});
        registry.add("minecraft:dark_oak_leaves", LEAVES, Mineable{0.2f, ToolKind::HOE}, Loot{}, Waterloggable{});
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
        registry.add("minecraft:crafting_table", Mineable{2.5f, ToolKind::AXE}, OpensWindow{WindowType::WORKBENCH});

        registry.add("minecraft:ender_chest", {CARDINAL_DIRECTION}, Mineable{22.5f, ToolKind::PICKAXE, ToolTier::WOOD},
             Loot{.item = "minecraft:obsidian", .count = 8}, HoldsPersonal{}, FacesPlayer{},
             OpensWindow{WindowType::CHEST}, Waterloggable{});
        
        registry.add("minecraft:frame", {FACING_DIRECTION, ITEM_FRAME_MAP_BIT, ITEM_FRAME_PHOTO_BIT}, Mineable{0.25f},
                     Collision{false}, Displays{}, Waterloggable{});

        // піч: розпалена це окремий блок, предмета в неї немає
        constexpr Smelter FURNACE{.cold = "minecraft:furnace", .hot = "minecraft:lit_furnace"};
        constexpr Mineable FURNACE_STONE{3.5f, ToolKind::PICKAXE, ToolTier::WOOD};

        registry.add(FURNACE.cold, {CARDINAL_DIRECTION}, FURNACE_STONE, FURNACE, FacesPlayer{},
                     OpensWindow{WindowType::FURNACE});
        registry.add(FURNACE.hot, {CARDINAL_DIRECTION}, FURNACE_STONE, FURNACE, FacesPlayer{},
                     OpensWindow{WindowType::FURNACE}, Loot{FURNACE.cold});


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
        registry.add("minecraft:glass", Mineable{0.3f}, Loot{});
        registry.add("minecraft:white_wool", Mineable{0.8f});
        registry.add("minecraft:red_wool", Mineable{0.8f});
        registry.add("minecraft:blue_wool", Mineable{0.8f});
        registry.add("minecraft:iron_block", Mineable{5.f, ToolKind::PICKAXE, ToolTier::STONE});
        registry.add("minecraft:gold_block", Mineable{3.f, ToolKind::PICKAXE, ToolTier::IRON});
        registry.add("minecraft:diamond_block", Mineable{5.f, ToolKind::PICKAXE, ToolTier::IRON});
        registry.add("minecraft:glowstone", Mineable{0.3f}, Loot{"minecraft:glowstone_dust"});
        registry.add("minecraft:sea_lantern", Mineable{0.3f}, Loot{"minecraft:prismarine_crystals"});

        return registry;
    }
} // namespace gc::world
