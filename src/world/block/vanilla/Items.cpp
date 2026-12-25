#include "Vanilla.hpp"
#include "world/block/BlockProperties.hpp"

// корисні предмети: механізми, меблі, редстоун
namespace gc::world {
    using namespace properties;

    void addItems(BlockRegistry& registry) {
        // miscFood
        registry.add("minecraft:cake", {BITE_COUNTER}, Mineable{0.5f}, Loot{});

        // bed
        registry.add("minecraft:bed", {DIRECTION_3, HEAD_PIECE_BIT, OCCUPIED_BIT}, Mineable{0.2f});
        registry.add("minecraft:straw_bed", {HEAD_PIECE_BIT, CARDINAL_DIRECTION, OCCUPIED_BIT}, Mineable{0.2f});

        registry.add("minecraft:torch", {TORCH_FACING_DIRECTION}, Mineable{0.f}, Collision{false});
        registry.add("minecraft:soul_torch", {TORCH_FACING_DIRECTION}, Mineable{0.f}, Collision{false});
        registry.add("minecraft:copper_torch", {TORCH_FACING_DIRECTION}, Mineable{0.f}, Collision{false});
        registry.add("minecraft:sea_pickle", {CLUSTER_COUNT, DEAD_BIT}, Mineable{0.f}, Collision{false});

        // lanterns
        registry.add("minecraft:lantern", {HANGING}, Mineable{3.5f});
        registry.add("minecraft:soul_lantern", {HANGING}, Mineable{3.5f});
        registry.add("minecraft:copper_lantern", {HANGING}, Mineable{3.5f});
        registry.add("minecraft:exposed_copper_lantern", {HANGING}, Mineable{3.5f});
        registry.add("minecraft:weathered_copper_lantern", {HANGING}, Mineable{3.5f});
        registry.add("minecraft:oxidized_copper_lantern", {HANGING}, Mineable{3.5f});
        registry.add("minecraft:waxed_copper_lantern", {HANGING}, Mineable{3.5f});
        registry.add("minecraft:waxed_exposed_copper_lantern", {HANGING}, Mineable{3.5f});
        registry.add("minecraft:waxed_weathered_copper_lantern", {HANGING}, Mineable{3.5f});
        registry.add("minecraft:waxed_oxidized_copper_lantern", {HANGING}, Mineable{3.5f});

        // candles
        registry.add("minecraft:candle", {CANDLES, LIT}, Mineable{0.1f});
        registry.add("minecraft:white_candle", {CANDLES, LIT}, Mineable{0.1f});
        registry.add("minecraft:orange_candle", {CANDLES, LIT}, Mineable{0.1f});
        registry.add("minecraft:magenta_candle", {CANDLES, LIT}, Mineable{0.1f});
        registry.add("minecraft:light_blue_candle", {CANDLES, LIT}, Mineable{0.1f});
        registry.add("minecraft:yellow_candle", {CANDLES, LIT}, Mineable{0.1f});
        registry.add("minecraft:lime_candle", {CANDLES, LIT}, Mineable{0.1f});
        registry.add("minecraft:pink_candle", {CANDLES, LIT}, Mineable{0.1f});
        registry.add("minecraft:gray_candle", {CANDLES, LIT}, Mineable{0.1f});
        registry.add("minecraft:light_gray_candle", {CANDLES, LIT}, Mineable{0.1f});
        registry.add("minecraft:cyan_candle", {CANDLES, LIT}, Mineable{0.1f});
        registry.add("minecraft:purple_candle", {CANDLES, LIT}, Mineable{0.1f});
        registry.add("minecraft:blue_candle", {CANDLES, LIT}, Mineable{0.1f});
        registry.add("minecraft:brown_candle", {CANDLES, LIT}, Mineable{0.1f});
        registry.add("minecraft:green_candle", {CANDLES, LIT}, Mineable{0.1f});
        registry.add("minecraft:red_candle", {CANDLES, LIT}, Mineable{0.1f});
        registry.add("minecraft:black_candle", {CANDLES, LIT}, Mineable{0.1f});

        registry.add("minecraft:crafting_table", Mineable{2.5f});
        registry.add("minecraft:cartography_table", Mineable{2.5f});
        registry.add("minecraft:fletching_table", Mineable{2.5f});
        registry.add("minecraft:smithing_table", Mineable{2.5f});
        registry.add("minecraft:beehive", {DIRECTION_3, HONEY_LEVEL}, Mineable{0.6f});
        registry.add("minecraft:suspicious_sand", {BRUSHED_PROGRESS, HANGING}, Mineable{0.25f}, Loot{});
        registry.add("minecraft:suspicious_gravel", {BRUSHED_PROGRESS, HANGING}, Mineable{0.25f}, Loot{});
        registry.add("minecraft:campfire", {EXTINGUISHED, CARDINAL_DIRECTION}, Mineable{2.f},
                     Loot{"minecraft:charcoal"});
        registry.add("minecraft:soul_campfire", {EXTINGUISHED, CARDINAL_DIRECTION}, Mineable{2.f},
                     Loot{"minecraft:soul_soil"});
        registry.add("minecraft:furnace", {CARDINAL_DIRECTION}, Mineable{3.5f, false});
        registry.add("minecraft:blast_furnace", {CARDINAL_DIRECTION}, Mineable{3.5f, false});
        registry.add("minecraft:smoker", {CARDINAL_DIRECTION}, Mineable{3.5f, false});
        registry.add("minecraft:respawn_anchor", {RESPAWN_ANCHOR_CHARGE}, Mineable{50.f, false});
        registry.add("minecraft:brewing_stand",
                     {BREWING_STAND_SLOT_A_BIT, BREWING_STAND_SLOT_B_BIT, BREWING_STAND_SLOT_C_BIT}, Mineable{0.5f});

        // anvil
        registry.add("minecraft:anvil", {CARDINAL_DIRECTION}, Mineable{5.f, false});
        registry.add("minecraft:chipped_anvil", {CARDINAL_DIRECTION}, Mineable{5.f, false});
        registry.add("minecraft:damaged_anvil", {CARDINAL_DIRECTION}, Mineable{5.f, false});

        registry.add("minecraft:grindstone", {ATTACHMENT, DIRECTION_3}, Mineable{2.f, false});
        registry.add("minecraft:enchanting_table", Mineable{5.f, false});
        registry.add("minecraft:bookshelf", Mineable{1.5f}, Loot{"minecraft:book"});
        registry.add("minecraft:chiseled_bookshelf", {BOOKS_STORED, DIRECTION_3}, Mineable{1.5f}, Loot{});

        // shelf
        registry.add("minecraft:oak_shelf", {CARDINAL_DIRECTION, POWERED_BIT, POWERED_SHELF_TYPE}, Mineable{2.f});
        registry.add("minecraft:spruce_shelf", {CARDINAL_DIRECTION, POWERED_BIT, POWERED_SHELF_TYPE}, Mineable{2.f});
        registry.add("minecraft:birch_shelf", {CARDINAL_DIRECTION, POWERED_BIT, POWERED_SHELF_TYPE}, Mineable{2.f});
        registry.add("minecraft:jungle_shelf", {CARDINAL_DIRECTION, POWERED_BIT, POWERED_SHELF_TYPE}, Mineable{2.f});
        registry.add("minecraft:acacia_shelf", {CARDINAL_DIRECTION, POWERED_BIT, POWERED_SHELF_TYPE}, Mineable{2.f});
        registry.add("minecraft:dark_oak_shelf", {CARDINAL_DIRECTION, POWERED_BIT, POWERED_SHELF_TYPE}, Mineable{2.f});
        registry.add("minecraft:mangrove_shelf", {CARDINAL_DIRECTION, POWERED_BIT, POWERED_SHELF_TYPE}, Mineable{2.f});
        registry.add("minecraft:poplar_shelf", {CARDINAL_DIRECTION, POWERED_BIT, POWERED_SHELF_TYPE}, Mineable{2.f});
        registry.add("minecraft:cherry_shelf", {CARDINAL_DIRECTION, POWERED_BIT, POWERED_SHELF_TYPE}, Mineable{2.f});
        registry.add("minecraft:pale_oak_shelf", {CARDINAL_DIRECTION, POWERED_BIT, POWERED_SHELF_TYPE}, Mineable{2.f});
        registry.add("minecraft:bamboo_shelf", {CARDINAL_DIRECTION, POWERED_BIT, POWERED_SHELF_TYPE}, Mineable{2.f});
        registry.add("minecraft:crimson_shelf", {CARDINAL_DIRECTION, POWERED_BIT, POWERED_SHELF_TYPE}, Mineable{2.f});
        registry.add("minecraft:warped_shelf", {CARDINAL_DIRECTION, POWERED_BIT, POWERED_SHELF_TYPE}, Mineable{2.f});

        registry.add("minecraft:lectern", {CARDINAL_DIRECTION, POWERED_BIT}, Mineable{2.5f});
        registry.add("minecraft:cauldron", {CAULDRON_LIQUID, FILL_LEVEL}, Mineable{2.f, false});
        registry.add("minecraft:composter", {COMPOSTER_FILL_LEVEL}, Mineable{0.6f});

        // chest
        registry.add("minecraft:chest", {CARDINAL_DIRECTION}, Mineable{2.5f});
        registry.add("minecraft:trapped_chest", {CARDINAL_DIRECTION}, Mineable{2.5f});
        registry.add("minecraft:ender_chest", {CARDINAL_DIRECTION}, Mineable{22.5f}, Loot{"minecraft:obsidian"});
        registry.add("minecraft:copper_chest", {CARDINAL_DIRECTION}, Mineable{3.f, false});
        registry.add("minecraft:exposed_copper_chest", {CARDINAL_DIRECTION}, Mineable{3.f, false});
        registry.add("minecraft:weathered_copper_chest", {CARDINAL_DIRECTION}, Mineable{3.f, false});
        registry.add("minecraft:oxidized_copper_chest", {CARDINAL_DIRECTION}, Mineable{3.f, false});
        registry.add("minecraft:waxed_copper_chest", {CARDINAL_DIRECTION}, Mineable{3.f, false});
        registry.add("minecraft:waxed_exposed_copper_chest", {CARDINAL_DIRECTION}, Mineable{3.f, false});
        registry.add("minecraft:waxed_weathered_copper_chest", {CARDINAL_DIRECTION}, Mineable{3.f, false});
        registry.add("minecraft:waxed_oxidized_copper_chest", {CARDINAL_DIRECTION}, Mineable{3.f, false});

        registry.add("minecraft:barrel", {FACING_DIRECTION, OPEN_BIT}, Mineable{2.5f});

        // shulkerBox
        registry.add("minecraft:undyed_shulker_box", Mineable{2.f});
        registry.add("minecraft:white_shulker_box", Mineable{2.f});
        registry.add("minecraft:light_gray_shulker_box", Mineable{2.f});
        registry.add("minecraft:gray_shulker_box", Mineable{2.f});
        registry.add("minecraft:black_shulker_box", Mineable{2.f});
        registry.add("minecraft:brown_shulker_box", Mineable{2.f});
        registry.add("minecraft:red_shulker_box", Mineable{2.f});
        registry.add("minecraft:orange_shulker_box", Mineable{2.f});
        registry.add("minecraft:yellow_shulker_box", Mineable{2.f});
        registry.add("minecraft:lime_shulker_box", Mineable{2.f});
        registry.add("minecraft:green_shulker_box", Mineable{2.f});
        registry.add("minecraft:cyan_shulker_box", Mineable{2.f});
        registry.add("minecraft:light_blue_shulker_box", Mineable{2.f});
        registry.add("minecraft:blue_shulker_box", Mineable{2.f});
        registry.add("minecraft:purple_shulker_box", Mineable{2.f});
        registry.add("minecraft:magenta_shulker_box", Mineable{2.f});
        registry.add("minecraft:pink_shulker_box", Mineable{2.f});

        // copper_golem_statue
        registry.add("minecraft:copper_golem_statue", {CARDINAL_DIRECTION}, Mineable{3.f});
        registry.add("minecraft:exposed_copper_golem_statue", {CARDINAL_DIRECTION}, Mineable{3.f});
        registry.add("minecraft:weathered_copper_golem_statue", {CARDINAL_DIRECTION}, Mineable{3.f});
        registry.add("minecraft:oxidized_copper_golem_statue", {CARDINAL_DIRECTION}, Mineable{3.f});
        registry.add("minecraft:waxed_copper_golem_statue", {CARDINAL_DIRECTION}, Mineable{3.f});
        registry.add("minecraft:waxed_exposed_copper_golem_statue", {CARDINAL_DIRECTION}, Mineable{3.f});
        registry.add("minecraft:waxed_weathered_copper_golem_statue", {CARDINAL_DIRECTION}, Mineable{3.f});
        registry.add("minecraft:waxed_oxidized_copper_golem_statue", {CARDINAL_DIRECTION}, Mineable{3.f});

        registry.add("minecraft:noteblock", Mineable{0.8f});
        registry.add("minecraft:jukebox", Mineable{2.f});

        registry.add("minecraft:glowstone", Mineable{0.3f}, Loot{"minecraft:glowstone_dust"});
        registry.add("minecraft:redstone_lamp", Mineable{0.3f});
        registry.add("minecraft:sea_lantern", Mineable{0.3f}, Loot{"minecraft:prismarine_crystals"});

        // hanging_sign
        registry.add("minecraft:oak_hanging_sign", {ATTACHED_BIT, FACING_DIRECTION, GROUND_SIGN_DIRECTION, HANGING},
                     Mineable{1.f});
        registry.add("minecraft:spruce_hanging_sign", {ATTACHED_BIT, FACING_DIRECTION, GROUND_SIGN_DIRECTION, HANGING},
                     Mineable{1.f});
        registry.add("minecraft:birch_hanging_sign", {ATTACHED_BIT, FACING_DIRECTION, GROUND_SIGN_DIRECTION, HANGING},
                     Mineable{1.f});
        registry.add("minecraft:jungle_hanging_sign", {ATTACHED_BIT, FACING_DIRECTION, GROUND_SIGN_DIRECTION, HANGING},
                     Mineable{1.f});
        registry.add("minecraft:acacia_hanging_sign", {ATTACHED_BIT, FACING_DIRECTION, GROUND_SIGN_DIRECTION, HANGING},
                     Mineable{1.f});
        registry.add("minecraft:dark_oak_hanging_sign",
                     {ATTACHED_BIT, FACING_DIRECTION, GROUND_SIGN_DIRECTION, HANGING}, Mineable{1.f});
        registry.add("minecraft:mangrove_hanging_sign",
                     {ATTACHED_BIT, FACING_DIRECTION, GROUND_SIGN_DIRECTION, HANGING}, Mineable{1.f});
        registry.add("minecraft:poplar_hanging_sign", {ATTACHED_BIT, FACING_DIRECTION, GROUND_SIGN_DIRECTION, HANGING},
                     Mineable{1.f});
        registry.add("minecraft:cherry_hanging_sign", {ATTACHED_BIT, FACING_DIRECTION, GROUND_SIGN_DIRECTION, HANGING},
                     Mineable{1.f});
        registry.add("minecraft:pale_oak_hanging_sign",
                     {ATTACHED_BIT, FACING_DIRECTION, GROUND_SIGN_DIRECTION, HANGING}, Mineable{1.f});
        registry.add("minecraft:bamboo_hanging_sign", {ATTACHED_BIT, FACING_DIRECTION, GROUND_SIGN_DIRECTION, HANGING},
                     Mineable{1.f});
        registry.add("minecraft:crimson_hanging_sign", {ATTACHED_BIT, FACING_DIRECTION, GROUND_SIGN_DIRECTION, HANGING},
                     Mineable{1.f});
        registry.add("minecraft:warped_hanging_sign", {ATTACHED_BIT, FACING_DIRECTION, GROUND_SIGN_DIRECTION, HANGING},
                     Mineable{1.f});

        registry.add("minecraft:frame", {FACING_DIRECTION, ITEM_FRAME_MAP_BIT, ITEM_FRAME_PHOTO_BIT}, Mineable{0.25f},
                     Collision{false});
        registry.add("minecraft:glow_frame", {FACING_DIRECTION, ITEM_FRAME_MAP_BIT, ITEM_FRAME_PHOTO_BIT},
                     Mineable{0.25f}, Collision{false});
        registry.add("minecraft:flower_pot", {UPDATE_BIT}, Mineable{0.f});

        // skull
        registry.add("minecraft:player_head", {FACING_DIRECTION}, Mineable{1.f});
        registry.add("minecraft:zombie_head", {FACING_DIRECTION}, Mineable{1.f});
        registry.add("minecraft:creeper_head", {FACING_DIRECTION}, Mineable{1.f});
        registry.add("minecraft:dragon_head", {FACING_DIRECTION}, Mineable{1.f});
        registry.add("minecraft:skeleton_skull", {FACING_DIRECTION}, Mineable{1.f});
        registry.add("minecraft:wither_skeleton_skull", {FACING_DIRECTION}, Mineable{1.f});
        registry.add("minecraft:piglin_head", {FACING_DIRECTION}, Mineable{1.f});

        // lightning_rod
        registry.add("minecraft:lightning_rod", {FACING_DIRECTION, POWERED_BIT}, Mineable{3.f, false});
        registry.add("minecraft:exposed_lightning_rod", {FACING_DIRECTION, POWERED_BIT}, Mineable{3.f, false});
        registry.add("minecraft:weathered_lightning_rod", {FACING_DIRECTION, POWERED_BIT}, Mineable{3.f, false});
        registry.add("minecraft:oxidized_lightning_rod", {FACING_DIRECTION, POWERED_BIT}, Mineable{3.f, false});
        registry.add("minecraft:waxed_lightning_rod", {FACING_DIRECTION, POWERED_BIT}, Mineable{3.f, false});
        registry.add("minecraft:waxed_exposed_lightning_rod", {FACING_DIRECTION, POWERED_BIT}, Mineable{3.f, false});
        registry.add("minecraft:waxed_weathered_lightning_rod", {FACING_DIRECTION, POWERED_BIT}, Mineable{3.f, false});
        registry.add("minecraft:waxed_oxidized_lightning_rod", {FACING_DIRECTION, POWERED_BIT}, Mineable{3.f, false});

        registry.add("minecraft:beacon", Mineable{3.f});
        registry.add("minecraft:bell", {ATTACHMENT, DIRECTION_3, TOGGLE_BIT}, Mineable{5.f});
        registry.add("minecraft:conduit", Mineable{3.f});
        registry.add("minecraft:stonecutter_block", {CARDINAL_DIRECTION}, Mineable{3.5f, false});
        registry.add("minecraft:heavy_core", Mineable{10.f});
        registry.add("minecraft:end_rod", {FACING_DIRECTION}, Mineable{0.f});

        // rail
        registry.add("minecraft:rail", {RAIL_DIRECTION_9}, Mineable{0.7f}, Collision{false});
        registry.add("minecraft:golden_rail", {RAIL_DATA_BIT, RAIL_DIRECTION_5}, Mineable{0.7f}, Collision{false});
        registry.add("minecraft:detector_rail", {RAIL_DATA_BIT, RAIL_DIRECTION_5}, Mineable{0.7f}, Collision{false});
        registry.add("minecraft:activator_rail", {RAIL_DATA_BIT, RAIL_DIRECTION_5}, Mineable{0.7f}, Collision{false});

        registry.add("minecraft:redstone_block", Mineable{5.f, false});
        registry.add("minecraft:redstone_torch", {TORCH_FACING_DIRECTION}, Mineable{0.f}, Collision{false});
        registry.add("minecraft:lever", {LEVER_DIRECTION, OPEN_BIT}, Mineable{0.5f}, Collision{false});

        // buttons
        registry.add("minecraft:wooden_button", {BUTTON_PRESSED_BIT, FACING_DIRECTION}, Mineable{0.5f},
                     Collision{false});
        registry.add("minecraft:spruce_button", {BUTTON_PRESSED_BIT, FACING_DIRECTION}, Mineable{0.5f},
                     Collision{false});
        registry.add("minecraft:birch_button", {BUTTON_PRESSED_BIT, FACING_DIRECTION}, Mineable{0.5f},
                     Collision{false});
        registry.add("minecraft:jungle_button", {BUTTON_PRESSED_BIT, FACING_DIRECTION}, Mineable{0.5f},
                     Collision{false});
        registry.add("minecraft:acacia_button", {BUTTON_PRESSED_BIT, FACING_DIRECTION}, Mineable{0.5f},
                     Collision{false});
        registry.add("minecraft:dark_oak_button", {BUTTON_PRESSED_BIT, FACING_DIRECTION}, Mineable{0.5f},
                     Collision{false});
        registry.add("minecraft:mangrove_button", {BUTTON_PRESSED_BIT, FACING_DIRECTION}, Mineable{0.5f},
                     Collision{false});
        registry.add("minecraft:poplar_button", {BUTTON_PRESSED_BIT, FACING_DIRECTION}, Mineable{0.5f},
                     Collision{false});
        registry.add("minecraft:cherry_button", {BUTTON_PRESSED_BIT, FACING_DIRECTION}, Mineable{0.5f},
                     Collision{false});
        registry.add("minecraft:pale_oak_button", {BUTTON_PRESSED_BIT, FACING_DIRECTION}, Mineable{0.5f},
                     Collision{false});
        registry.add("minecraft:bamboo_button", {BUTTON_PRESSED_BIT, FACING_DIRECTION}, Mineable{0.5f},
                     Collision{false});
        registry.add("minecraft:stone_button", {BUTTON_PRESSED_BIT, FACING_DIRECTION}, Mineable{0.5f},
                     Collision{false});
        registry.add("minecraft:crimson_button", {BUTTON_PRESSED_BIT, FACING_DIRECTION}, Mineable{0.5f},
                     Collision{false});
        registry.add("minecraft:warped_button", {BUTTON_PRESSED_BIT, FACING_DIRECTION}, Mineable{0.5f},
                     Collision{false});
        registry.add("minecraft:polished_blackstone_button", {BUTTON_PRESSED_BIT, FACING_DIRECTION}, Mineable{0.5f},
                     Collision{false});

        registry.add("minecraft:tripwire_hook", {ATTACHED_BIT, DIRECTION_3, POWERED_BIT}, Mineable{0.f},
                     Collision{false});

        // pressurePlate
        registry.add("minecraft:wooden_pressure_plate", {REDSTONE_SIGNAL}, Mineable{0.5f}, Collision{false});
        registry.add("minecraft:spruce_pressure_plate", {REDSTONE_SIGNAL}, Mineable{0.5f}, Collision{false});
        registry.add("minecraft:birch_pressure_plate", {REDSTONE_SIGNAL}, Mineable{0.5f}, Collision{false});
        registry.add("minecraft:jungle_pressure_plate", {REDSTONE_SIGNAL}, Mineable{0.5f}, Collision{false});
        registry.add("minecraft:acacia_pressure_plate", {REDSTONE_SIGNAL}, Mineable{0.5f}, Collision{false});
        registry.add("minecraft:dark_oak_pressure_plate", {REDSTONE_SIGNAL}, Mineable{0.5f}, Collision{false});
        registry.add("minecraft:mangrove_pressure_plate", {REDSTONE_SIGNAL}, Mineable{0.5f}, Collision{false});
        registry.add("minecraft:poplar_pressure_plate", {REDSTONE_SIGNAL}, Mineable{0.5f}, Collision{false});
        registry.add("minecraft:cherry_pressure_plate", {REDSTONE_SIGNAL}, Mineable{0.5f}, Collision{false});
        registry.add("minecraft:pale_oak_pressure_plate", {REDSTONE_SIGNAL}, Mineable{0.5f}, Collision{false});
        registry.add("minecraft:bamboo_pressure_plate", {REDSTONE_SIGNAL}, Mineable{0.5f}, Collision{false});
        registry.add("minecraft:crimson_pressure_plate", {REDSTONE_SIGNAL}, Mineable{0.5f}, Collision{false});
        registry.add("minecraft:warped_pressure_plate", {REDSTONE_SIGNAL}, Mineable{0.5f}, Collision{false});
        registry.add("minecraft:stone_pressure_plate", {REDSTONE_SIGNAL}, Mineable{0.5f}, Collision{false});
        registry.add("minecraft:light_weighted_pressure_plate", {REDSTONE_SIGNAL}, Mineable{0.5f}, Collision{false});
        registry.add("minecraft:heavy_weighted_pressure_plate", {REDSTONE_SIGNAL}, Mineable{0.5f}, Collision{false});
        registry.add("minecraft:polished_blackstone_pressure_plate", {REDSTONE_SIGNAL}, Mineable{0.5f},
                     Collision{false});

        registry.add("minecraft:observer", {FACING_DIRECTION_NAME, POWERED_BIT}, Mineable{3.f, false});
        registry.add("minecraft:daylight_detector", {REDSTONE_SIGNAL}, Mineable{0.2f});
        registry.add("minecraft:hopper", {FACING_DIRECTION, TOGGLE_BIT}, Mineable{3.f, false});
        registry.add("minecraft:dropper", {FACING_DIRECTION, TRIGGERED_BIT}, Mineable{3.5f, false});
        registry.add("minecraft:dispenser", {FACING_DIRECTION, TRIGGERED_BIT}, Mineable{3.5f, false});
        registry.add("minecraft:crafter", {CRAFTING, ORIENTATION, TRIGGERED_BIT}, Mineable{1.5f});
        registry.add("minecraft:piston", {FACING_DIRECTION}, Mineable{1.5f});
        registry.add("minecraft:sticky_piston", {FACING_DIRECTION}, Mineable{1.5f});
        registry.add("minecraft:tnt", {EXPLODE_BIT}, Mineable{0.f});
        registry.add("minecraft:loom", {DIRECTION_3}, Mineable{2.5f});

        // chains
        registry.add("minecraft:iron_chain", {PILLAR_AXIS}, Mineable{5.f, false});
        registry.add("minecraft:copper_chain", {PILLAR_AXIS}, Mineable{5.f, false});
        registry.add("minecraft:exposed_copper_chain", {PILLAR_AXIS}, Mineable{5.f, false});
        registry.add("minecraft:weathered_copper_chain", {PILLAR_AXIS}, Mineable{5.f, false});
        registry.add("minecraft:oxidized_copper_chain", {PILLAR_AXIS}, Mineable{5.f, false});
        registry.add("minecraft:waxed_copper_chain", {PILLAR_AXIS}, Mineable{5.f, false});
        registry.add("minecraft:waxed_exposed_copper_chain", {PILLAR_AXIS}, Mineable{5.f, false});
        registry.add("minecraft:waxed_weathered_copper_chain", {PILLAR_AXIS}, Mineable{5.f, false});
        registry.add("minecraft:waxed_oxidized_copper_chain", {PILLAR_AXIS}, Mineable{5.f, false});

        registry.add("minecraft:target", Mineable{0.5f});
        registry.add("minecraft:decorated_pot", {DIRECTION_3}, Mineable{0.f});

        // chemistrytable
        registry.add("minecraft:element_constructor", {DIRECTION_3}, Mineable{2.5f});
        registry.add("minecraft:compound_creator", {DIRECTION_3}, Mineable{2.5f});
        registry.add("minecraft:lab_table", {DIRECTION_3}, Mineable{2.5f});
        registry.add("minecraft:material_reducer", {DIRECTION_3}, Mineable{2.5f});

        // products
        registry.add("minecraft:underwater_torch", {TORCH_FACING_DIRECTION}, Mineable{0.f}, Collision{false});
        registry.add("minecraft:underwater_tnt", {EXPLODE_BIT}, Mineable{0.f}, Loot{"minecraft:tnt"});
        registry.add("minecraft:chemical_heat", Mineable{2.5f, false});
        registry.add("minecraft:colored_torch_blue", {TORCH_FACING_DIRECTION}, Mineable{0.f}, Collision{false});
        registry.add("minecraft:colored_torch_purple", {TORCH_FACING_DIRECTION}, Mineable{0.f}, Collision{false});
        registry.add("minecraft:colored_torch_red", {TORCH_FACING_DIRECTION}, Mineable{0.f}, Collision{false});
        registry.add("minecraft:colored_torch_green", {TORCH_FACING_DIRECTION}, Mineable{0.f}, Collision{false});
        registry.add("minecraft:hard_glass", Mineable{10.f});
        registry.add("minecraft:hard_glass_pane",
                     {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST}, Mineable{10.f});
        registry.add("minecraft:hard_white_stained_glass", Mineable{10.f});
        registry.add("minecraft:hard_orange_stained_glass", Mineable{10.f});
        registry.add("minecraft:hard_magenta_stained_glass", Mineable{10.f});
        registry.add("minecraft:hard_light_blue_stained_glass", Mineable{10.f});
        registry.add("minecraft:hard_yellow_stained_glass", Mineable{10.f});
        registry.add("minecraft:hard_lime_stained_glass", Mineable{10.f});
        registry.add("minecraft:hard_pink_stained_glass", Mineable{10.f});
        registry.add("minecraft:hard_gray_stained_glass", Mineable{10.f});
        registry.add("minecraft:hard_light_gray_stained_glass", Mineable{10.f});
        registry.add("minecraft:hard_cyan_stained_glass", Mineable{10.f});
        registry.add("minecraft:hard_purple_stained_glass", Mineable{10.f});
        registry.add("minecraft:hard_blue_stained_glass", Mineable{10.f});
        registry.add("minecraft:hard_brown_stained_glass", Mineable{10.f});
        registry.add("minecraft:hard_green_stained_glass", Mineable{10.f});
        registry.add("minecraft:hard_red_stained_glass", Mineable{10.f});
        registry.add("minecraft:hard_black_stained_glass", Mineable{10.f});
        registry.add("minecraft:hard_white_stained_glass_pane",
                     {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST}, Mineable{10.f});
        registry.add("minecraft:hard_orange_stained_glass_pane",
                     {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST}, Mineable{10.f});
        registry.add("minecraft:hard_magenta_stained_glass_pane",
                     {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST}, Mineable{10.f});
        registry.add("minecraft:hard_light_blue_stained_glass_pane",
                     {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST}, Mineable{10.f});
        registry.add("minecraft:hard_yellow_stained_glass_pane",
                     {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST}, Mineable{10.f});
        registry.add("minecraft:hard_lime_stained_glass_pane",
                     {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST}, Mineable{10.f});
        registry.add("minecraft:hard_pink_stained_glass_pane",
                     {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST}, Mineable{10.f});
        registry.add("minecraft:hard_gray_stained_glass_pane",
                     {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST}, Mineable{10.f});
        registry.add("minecraft:hard_light_gray_stained_glass_pane",
                     {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST}, Mineable{10.f});
        registry.add("minecraft:hard_cyan_stained_glass_pane",
                     {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST}, Mineable{10.f});
        registry.add("minecraft:hard_purple_stained_glass_pane",
                     {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST}, Mineable{10.f});
        registry.add("minecraft:hard_blue_stained_glass_pane",
                     {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST}, Mineable{10.f});
        registry.add("minecraft:hard_brown_stained_glass_pane",
                     {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST}, Mineable{10.f});
        registry.add("minecraft:hard_green_stained_glass_pane",
                     {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST}, Mineable{10.f});
        registry.add("minecraft:hard_red_stained_glass_pane",
                     {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST}, Mineable{10.f});
        registry.add("minecraft:hard_black_stained_glass_pane",
                     {CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_WEST}, Mineable{10.f});
    }
}  // namespace gc::world
