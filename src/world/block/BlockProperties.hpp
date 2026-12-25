#pragma once

#include "BlockProperty.hpp"

// Усі властивості ванільних блоків. Число в кінці імені: найбільше значення,
// бо в різних блоків та сама властивість має різні межі
namespace gc::world::properties {
    inline constexpr BlockProperty ACTIVE = flag("active");
    inline constexpr BlockProperty AGE_2 = number("age", 2);
    inline constexpr BlockProperty AGE_3 = number("age", 3);
    inline constexpr BlockProperty AGE_5 = number("age", 5);
    inline constexpr BlockProperty AGE_15 = number("age", 15);
    inline constexpr BlockProperty AGE_BIT = flag("age_bit");
    inline constexpr BlockProperty ATTACHED_BIT = flag("attached_bit");
    inline constexpr BlockProperty ATTACHMENT = words("attachment", {"standing", "hanging", "side", "multiple"});
    inline constexpr BlockProperty BAMBOO_LEAF_SIZE =
            words("bamboo_leaf_size", {"no_leaves", "small_leaves", "large_leaves"});
    inline constexpr BlockProperty BAMBOO_STALK_THICKNESS = words("bamboo_stalk_thickness", {"thin", "thick"});
    inline constexpr BlockProperty BIG_DRIPLEAF_HEAD = flag("big_dripleaf_head");
    inline constexpr BlockProperty BIG_DRIPLEAF_TILT =
            words("big_dripleaf_tilt", {"none", "unstable", "partial_tilt", "full_tilt"});
    inline constexpr BlockProperty BITE_COUNTER = number("bite_counter", 6);
    inline constexpr BlockProperty BLOOM = flag("bloom");
    inline constexpr BlockProperty BOOKS_STORED = number("books_stored", 63);
    inline constexpr BlockProperty BREWING_STAND_SLOT_A_BIT = flag("brewing_stand_slot_a_bit");
    inline constexpr BlockProperty BREWING_STAND_SLOT_B_BIT = flag("brewing_stand_slot_b_bit");
    inline constexpr BlockProperty BREWING_STAND_SLOT_C_BIT = flag("brewing_stand_slot_c_bit");
    inline constexpr BlockProperty BRUSHED_PROGRESS = number("brushed_progress", 3);
    inline constexpr BlockProperty BUTTON_PRESSED_BIT = flag("button_pressed_bit");
    inline constexpr BlockProperty CAN_SUMMON = flag("can_summon");
    inline constexpr BlockProperty CANDLES = number("candles", 3);
    inline constexpr BlockProperty CAULDRON_LIQUID = words("cauldron_liquid", {"water", "lava", "powder_snow"});
    inline constexpr BlockProperty CLUSTER_COUNT = number("cluster_count", 3);
    inline constexpr BlockProperty COMPOSTER_FILL_LEVEL = number("composter_fill_level", 8);
    inline constexpr BlockProperty CONDITIONAL_BIT = flag("conditional_bit");
    inline constexpr BlockProperty CORAL_DIRECTION = number("coral_direction", 3);
    inline constexpr BlockProperty CORAL_FAN_DIRECTION = number("coral_fan_direction", 1);
    inline constexpr BlockProperty COVERED_BIT = flag("covered_bit");
    inline constexpr BlockProperty CRACKED_STATE = words("cracked_state", {"no_cracks", "cracked", "max_cracked"});
    inline constexpr BlockProperty CRAFTING = flag("crafting");
    inline constexpr BlockProperty CREAKING_HEART_STATE =
            words("creaking_heart_state", {"uprooted", "dormant", "awake"});
    inline constexpr BlockProperty DEAD_BIT = flag("dead_bit");
    inline constexpr BlockProperty DEPRECATED = number("deprecated", 3);
    inline constexpr BlockProperty DIRECTION_3 = number("direction", 3);
    inline constexpr BlockProperty DIRECTION_15 = number("direction", 15);
    inline constexpr BlockProperty DISARMED_BIT = flag("disarmed_bit");
    inline constexpr BlockProperty DOOR_HINGE_BIT = flag("door_hinge_bit");
    inline constexpr BlockProperty DRAG_DOWN = flag("drag_down");
    inline constexpr BlockProperty DRIPSTONE_THICKNESS =
            words("dripstone_thickness", {"tip", "frustum", "middle", "base", "merge"});
    inline constexpr BlockProperty END_PORTAL_EYE_BIT = flag("end_portal_eye_bit");
    inline constexpr BlockProperty EXPLODE_BIT = flag("explode_bit");
    inline constexpr BlockProperty EXTINGUISHED = flag("extinguished");
    inline constexpr BlockProperty FACING_DIRECTION = number("facing_direction", 5);
    inline constexpr BlockProperty FILL_LEVEL = number("fill_level", 6);
    inline constexpr BlockProperty GROUND_SIGN_DIRECTION = number("ground_sign_direction", 15);
    inline constexpr BlockProperty GROWING_PLANT_AGE = number("growing_plant_age", 25);
    inline constexpr BlockProperty GROWTH_1 = number("growth", 1);
    inline constexpr BlockProperty GROWTH_7 = number("growth", 7);
    inline constexpr BlockProperty HANGING = flag("hanging");
    inline constexpr BlockProperty HEAD_PIECE_BIT = flag("head_piece_bit");
    inline constexpr BlockProperty HEIGHT = number("height", 7);
    inline constexpr BlockProperty HONEY_LEVEL = number("honey_level", 5);
    inline constexpr BlockProperty HUGE_MUSHROOM_BITS = number("huge_mushroom_bits", 15);
    inline constexpr BlockProperty IN_WALL_BIT = flag("in_wall_bit");
    inline constexpr BlockProperty INFINIBURN_BIT = flag("infiniburn_bit");
    inline constexpr BlockProperty ITEM_FRAME_MAP_BIT = flag("item_frame_map_bit");
    inline constexpr BlockProperty ITEM_FRAME_PHOTO_BIT = flag("item_frame_photo_bit");
    inline constexpr BlockProperty KELP_AGE = number("kelp_age", 25);
    inline constexpr BlockProperty LEVER_DIRECTION = words(
            "lever_direction",
            {"down_east_west", "east", "west", "south", "north", "up_north_south", "up_east_west", "down_north_south"});
    inline constexpr BlockProperty LIQUID_DEPTH = number("liquid_depth", 15);
    inline constexpr BlockProperty LIT = flag("lit");
    inline constexpr BlockProperty BLOCK_FACE =
            words("minecraft:block_face", {"down", "up", "north", "south", "west", "east"});
    inline constexpr BlockProperty CARDINAL_DIRECTION =
            words("minecraft:cardinal_direction", {"south", "west", "north", "east"});
    inline constexpr BlockProperty CONNECTION_DOWN = flag("minecraft:connection_down");
    inline constexpr BlockProperty CONNECTION_EAST = flag("minecraft:connection_east");
    inline constexpr BlockProperty CONNECTION_NORTH = flag("minecraft:connection_north");
    inline constexpr BlockProperty CONNECTION_SOUTH = flag("minecraft:connection_south");
    inline constexpr BlockProperty CONNECTION_UP = flag("minecraft:connection_up");
    inline constexpr BlockProperty CONNECTION_WEST = flag("minecraft:connection_west");
    inline constexpr BlockProperty CORNER =
            words("minecraft:corner", {"none", "inner_left", "inner_right", "outer_left", "outer_right"});
    inline constexpr BlockProperty FACING_DIRECTION_NAME =
            words("minecraft:facing_direction", {"down", "up", "north", "south", "west", "east"});
    inline constexpr BlockProperty VERTICAL_HALF = words("minecraft:vertical_half", {"bottom", "top"});
    inline constexpr BlockProperty MOISTURIZED_AMOUNT = number("moisturized_amount", 7);
    inline constexpr BlockProperty MULTI_FACE_DIRECTION_BITS = number("multi_face_direction_bits", 63);
    inline constexpr BlockProperty NATURAL = flag("natural");
    inline constexpr BlockProperty OCCUPIED_BIT = flag("occupied_bit");
    inline constexpr BlockProperty OMINOUS = flag("ominous");
    inline constexpr BlockProperty OPEN_BIT = flag("open_bit");
    inline constexpr BlockProperty ORIENTATION =
            words("orientation", {"down_east", "down_north", "down_south", "down_west", "up_east", "up_north",
                                  "up_south", "up_west", "west_up", "east_up", "north_up", "south_up"});
    inline constexpr BlockProperty OUTPUT_LIT_BIT = flag("output_lit_bit");
    inline constexpr BlockProperty OUTPUT_SUBTRACT_BIT = flag("output_subtract_bit");
    inline constexpr BlockProperty PALE_MOSS_CARPET_SIDE_EAST =
            words("pale_moss_carpet_side_east", {"none", "short", "tall"});
    inline constexpr BlockProperty PALE_MOSS_CARPET_SIDE_NORTH =
            words("pale_moss_carpet_side_north", {"none", "short", "tall"});
    inline constexpr BlockProperty PALE_MOSS_CARPET_SIDE_SOUTH =
            words("pale_moss_carpet_side_south", {"none", "short", "tall"});
    inline constexpr BlockProperty PALE_MOSS_CARPET_SIDE_WEST =
            words("pale_moss_carpet_side_west", {"none", "short", "tall"});
    inline constexpr BlockProperty PERSISTENT_BIT = flag("persistent_bit");
    inline constexpr BlockProperty PILLAR_AXIS = words("pillar_axis", {"y", "x", "z"});
    inline constexpr BlockProperty PORTAL_AXIS = words("portal_axis", {"unknown", "x", "z"});
    inline constexpr BlockProperty POTENT_SULFUR_STATE =
            words("potent_sulfur_state", {"dry", "wet", "dormant", "erupting", "continuous"});
    inline constexpr BlockProperty POWERED_BIT = flag("powered_bit");
    inline constexpr BlockProperty POWERED_SHELF_TYPE = number("powered_shelf_type", 3);
    inline constexpr BlockProperty PROPAGULE_STAGE = number("propagule_stage", 4);
    inline constexpr BlockProperty RAIL_DATA_BIT = flag("rail_data_bit");
    inline constexpr BlockProperty RAIL_DIRECTION_5 = number("rail_direction", 5);
    inline constexpr BlockProperty RAIL_DIRECTION_9 = number("rail_direction", 9);
    inline constexpr BlockProperty REDSTONE_EAST = words("redstone_east", {"none", "side", "up"});
    inline constexpr BlockProperty REDSTONE_NORTH = words("redstone_north", {"none", "side", "up"});
    inline constexpr BlockProperty REDSTONE_SIGNAL = number("redstone_signal", 15);
    inline constexpr BlockProperty REDSTONE_SOUTH = words("redstone_south", {"none", "side", "up"});
    inline constexpr BlockProperty REDSTONE_WEST = words("redstone_west", {"none", "side", "up"});
    inline constexpr BlockProperty REHYDRATION_LEVEL = number("rehydration_level", 3);
    inline constexpr BlockProperty REPEATER_DELAY = number("repeater_delay", 3);
    inline constexpr BlockProperty RESPAWN_ANCHOR_CHARGE = number("respawn_anchor_charge", 4);
    inline constexpr BlockProperty ROTATION = number("rotation", 3);
    inline constexpr BlockProperty SCULK_SENSOR_PHASE = number("sculk_sensor_phase", 2);
    inline constexpr BlockProperty SEA_GRASS_TYPE = words("sea_grass_type", {"default", "double_top", "double_bot"});
    inline constexpr BlockProperty STABILITY = number("stability", 7);
    inline constexpr BlockProperty STABILITY_CHECK = flag("stability_check");
    inline constexpr BlockProperty STRUCTURE_BLOCK_TYPE =
            words("structure_block_type", {"data", "save", "load", "corner", "invalid", "export"});
    inline constexpr BlockProperty SUSPENDED_BIT = flag("suspended_bit");
    inline constexpr BlockProperty TIP = flag("tip");
    inline constexpr BlockProperty TOGGLE_BIT = flag("toggle_bit");
    inline constexpr BlockProperty TORCH_FACING_DIRECTION =
            words("torch_facing_direction", {"unknown", "west", "east", "north", "south", "top"});
    inline constexpr BlockProperty TRIAL_SPAWNER_STATE = number("trial_spawner_state", 5);
    inline constexpr BlockProperty TRIGGERED_BIT = flag("triggered_bit");
    inline constexpr BlockProperty TURTLE_EGG_COUNT =
            words("turtle_egg_count", {"one_egg", "two_egg", "three_egg", "four_egg"});
    inline constexpr BlockProperty TWISTING_VINES_AGE = number("twisting_vines_age", 25);
    inline constexpr BlockProperty UPDATE_BIT = flag("update_bit");
    inline constexpr BlockProperty UPPER_BLOCK_BIT = flag("upper_block_bit");
    inline constexpr BlockProperty UPSIDE_DOWN_BIT = flag("upside_down_bit");
    inline constexpr BlockProperty VAULT_STATE = words("vault_state", {"inactive", "active", "unlocking", "ejecting"});
    inline constexpr BlockProperty VINE_DIRECTION_BITS = number("vine_direction_bits", 15);
    inline constexpr BlockProperty WALL_CONNECTION_TYPE_EAST =
            words("wall_connection_type_east", {"none", "short", "tall"});
    inline constexpr BlockProperty WALL_CONNECTION_TYPE_NORTH =
            words("wall_connection_type_north", {"none", "short", "tall"});
    inline constexpr BlockProperty WALL_CONNECTION_TYPE_SOUTH =
            words("wall_connection_type_south", {"none", "short", "tall"});
    inline constexpr BlockProperty WALL_CONNECTION_TYPE_WEST =
            words("wall_connection_type_west", {"none", "short", "tall"});
    inline constexpr BlockProperty WALL_POST_BIT = flag("wall_post_bit");
    inline constexpr BlockProperty WEEPING_VINES_AGE = number("weeping_vines_age", 25);
    inline constexpr BlockProperty WEIRDO_DIRECTION = number("weirdo_direction", 3);
}  // namespace gc::world::properties
