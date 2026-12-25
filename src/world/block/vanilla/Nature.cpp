#include "Vanilla.hpp"
#include "world/block/BlockProperties.hpp"

// природа
namespace gc::world {
    using namespace properties;

    void addNature(BlockRegistry& registry) {
        registry.add("minecraft:nether_wart_block", Mineable{1.f});
        registry.add("minecraft:warped_wart_block", Mineable{1.f});
        registry.add("minecraft:shroomlight", Mineable{1.f});
        registry.add("minecraft:crimson_nylium", Mineable{0.4f, false}, Loot{"minecraft:netherrack"});
        registry.add("minecraft:warped_nylium", Mineable{0.4f, false}, Loot{"minecraft:netherrack"});
        registry.add("minecraft:netherrack", Mineable{0.4f, false});
        registry.add("minecraft:soul_soil", Mineable{0.5f});
        registry.add("minecraft:grass_block", Mineable{0.6f}, Loot{"minecraft:dirt"});
        registry.add("minecraft:podzol", Mineable{0.5f}, Loot{"minecraft:dirt"});
        registry.add("minecraft:mycelium", Mineable{0.6f}, Loot{"minecraft:dirt"});
        registry.add("minecraft:grass_path", Mineable{0.65f}, Loot{"minecraft:dirt"});
        registry.add("minecraft:dirt", Mineable{0.5f});
        registry.add("minecraft:coarse_dirt", Mineable{0.5f});
        registry.add("minecraft:dirt_with_roots", Mineable{0.5f});
        registry.add("minecraft:farmland", {MOISTURIZED_AMOUNT}, Mineable{0.6f}, Loot{"minecraft:dirt"});
        registry.add("minecraft:mud", Mineable{0.5f});
        registry.add("minecraft:clay", Mineable{0.6f}, Loot{"minecraft:clay_ball"});

        // ore
        registry.add("minecraft:iron_ore", Mineable{3.f, false}, Loot{"minecraft:raw_iron"});
        registry.add("minecraft:gold_ore", Mineable{3.f, false}, Loot{"minecraft:raw_gold"});
        registry.add("minecraft:diamond_ore", Mineable{3.f, false}, Loot{"minecraft:diamond"});
        registry.add("minecraft:lapis_ore", Mineable{3.f, false}, Loot{"minecraft:lapis_lazuli"});
        registry.add("minecraft:redstone_ore", Mineable{3.f, false}, Loot{"minecraft:redstone"});
        registry.add("minecraft:coal_ore", Mineable{3.f, false}, Loot{"minecraft:coal"});
        registry.add("minecraft:copper_ore", Mineable{3.f, false}, Loot{"minecraft:raw_copper"});
        registry.add("minecraft:emerald_ore", Mineable{3.f, false}, Loot{"minecraft:emerald"});
        registry.add("minecraft:quartz_ore", Mineable{3.f, false}, Loot{"minecraft:quartz"});
        registry.add("minecraft:nether_gold_ore", Mineable{3.f, false}, Loot{"minecraft:gold_nugget"});
        registry.add("minecraft:ancient_debris", Mineable{30.f, false});
        registry.add("minecraft:deepslate_iron_ore", Mineable{4.5f, false}, Loot{"minecraft:raw_iron"});
        registry.add("minecraft:deepslate_gold_ore", Mineable{4.5f, false}, Loot{"minecraft:raw_gold"});
        registry.add("minecraft:deepslate_diamond_ore", Mineable{4.5f, false}, Loot{"minecraft:diamond"});
        registry.add("minecraft:deepslate_lapis_ore", Mineable{4.5f, false}, Loot{"minecraft:lapis_lazuli"});
        registry.add("minecraft:deepslate_redstone_ore", Mineable{4.5f, false}, Loot{"minecraft:redstone"});
        registry.add("minecraft:deepslate_emerald_ore", Mineable{4.5f, false}, Loot{"minecraft:emerald"});
        registry.add("minecraft:deepslate_coal_ore", Mineable{4.5f, false}, Loot{"minecraft:coal"});
        registry.add("minecraft:deepslate_copper_ore", Mineable{4.5f, false}, Loot{"minecraft:raw_copper"});

        // stone
        registry.add("minecraft:stone", Mineable{1.5f, false}, Loot{"minecraft:cobblestone"});
        registry.add("minecraft:granite", Mineable{1.5f, false});
        registry.add("minecraft:diorite", Mineable{1.5f, false});
        registry.add("minecraft:andesite", Mineable{1.5f, false});
        registry.add("minecraft:blackstone", Mineable{1.5f, false});
        registry.add("minecraft:deepslate", {PILLAR_AXIS}, Mineable{3.f, false}, Loot{"minecraft:cobbled_deepslate"});
        registry.add("minecraft:tuff", Mineable{1.5f, false});
        registry.add("minecraft:basalt", {PILLAR_AXIS}, Mineable{1.25f, false});
        registry.add("minecraft:polished_granite", Mineable{1.5f, false});
        registry.add("minecraft:polished_diorite", Mineable{1.5f, false});
        registry.add("minecraft:polished_andesite", Mineable{1.5f, false});
        registry.add("minecraft:polished_blackstone", Mineable{2.f, false});
        registry.add("minecraft:polished_deepslate", Mineable{3.5f, false});
        registry.add("minecraft:polished_tuff", Mineable{1.5f, false});
        registry.add("minecraft:polished_basalt", {PILLAR_AXIS}, Mineable{1.25f, false});
        registry.add("minecraft:smooth_basalt", Mineable{1.25f, false});
        registry.add("minecraft:cinnabar", Mineable{1.5f, false});
        registry.add("minecraft:polished_cinnabar", Mineable{1.5f, false});
        registry.add("minecraft:sulfur", Mineable{1.5f, false});
        registry.add("minecraft:potent_sulfur", {POTENT_SULFUR_STATE}, Mineable{1.5f, false});
        registry.add("minecraft:polished_sulfur", Mineable{1.5f, false});
        registry.add("minecraft:calcite", Mineable{0.75f, false});

        registry.add("minecraft:gravel", Mineable{0.6f});
        registry.add("minecraft:sand", Mineable{0.5f});
        registry.add("minecraft:red_sand", Mineable{0.5f});
        registry.add("minecraft:cactus", {AGE_15}, Mineable{0.4f});

        // log
        registry.add("minecraft:oak_log", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:stripped_oak_log", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:spruce_log", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:stripped_spruce_log", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:birch_log", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:stripped_birch_log", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:jungle_log", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:stripped_jungle_log", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:acacia_log", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:stripped_acacia_log", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:dark_oak_log", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:stripped_dark_oak_log", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:mangrove_log", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:stripped_mangrove_log", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:poplar_log", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:stripped_poplar_log", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:cherry_log", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:stripped_cherry_log", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:pale_oak_log", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:stripped_pale_oak_log", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:crimson_stem", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:stripped_crimson_stem", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:warped_stem", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:stripped_warped_stem", {PILLAR_AXIS}, Mineable{2.f});

        // wood
        registry.add("minecraft:oak_wood", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:stripped_oak_wood", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:spruce_wood", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:stripped_spruce_wood", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:birch_wood", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:stripped_birch_wood", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:jungle_wood", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:stripped_jungle_wood", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:acacia_wood", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:stripped_acacia_wood", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:dark_oak_wood", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:stripped_dark_oak_wood", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:mangrove_wood", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:stripped_mangrove_wood", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:poplar_wood", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:stripped_poplar_wood", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:cherry_wood", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:stripped_cherry_wood", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:pale_oak_wood", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:stripped_pale_oak_wood", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:crimson_hyphae", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:stripped_crimson_hyphae", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:warped_hyphae", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:stripped_warped_hyphae", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:bamboo_block", {PILLAR_AXIS}, Mineable{2.f});
        registry.add("minecraft:stripped_bamboo_block", {PILLAR_AXIS}, Mineable{2.f});

        // leaves
        registry.add("minecraft:oak_leaves", {PERSISTENT_BIT, UPDATE_BIT}, Mineable{0.2f},
                     Loot{});  // випадкове: oak_sapling, stick, apple
        registry.add("minecraft:spruce_leaves", {PERSISTENT_BIT, UPDATE_BIT}, Mineable{0.2f},
                     Loot{});  // випадкове: spruce_sapling, stick
        registry.add("minecraft:birch_leaves", {PERSISTENT_BIT, UPDATE_BIT}, Mineable{0.2f},
                     Loot{});  // випадкове: birch_sapling, stick
        registry.add("minecraft:jungle_leaves", {PERSISTENT_BIT, UPDATE_BIT}, Mineable{0.2f},
                     Loot{});  // випадкове: jungle_sapling, stick
        registry.add("minecraft:acacia_leaves", {PERSISTENT_BIT, UPDATE_BIT}, Mineable{0.2f},
                     Loot{});  // випадкове: acacia_sapling, stick
        registry.add("minecraft:dark_oak_leaves", {PERSISTENT_BIT, UPDATE_BIT}, Mineable{0.2f},
                     Loot{});  // випадкове: dark_oak_sapling, stick, apple
        registry.add("minecraft:mangrove_leaves", {PERSISTENT_BIT, UPDATE_BIT}, Mineable{0.2f},
                     Loot{"minecraft:stick"});
        registry.add("minecraft:red_poplar_leaves", {PERSISTENT_BIT, UPDATE_BIT}, Mineable{0.2f},
                     Loot{});  // випадкове: poplar_sapling, stick
        registry.add("minecraft:orange_poplar_leaves", {PERSISTENT_BIT, UPDATE_BIT}, Mineable{0.2f},
                     Loot{});  // випадкове: poplar_sapling, stick
        registry.add("minecraft:yellow_poplar_leaves", {PERSISTENT_BIT, UPDATE_BIT}, Mineable{0.2f},
                     Loot{});  // випадкове: poplar_sapling, stick
        registry.add("minecraft:cherry_leaves", {PERSISTENT_BIT, UPDATE_BIT}, Mineable{0.2f},
                     Loot{});  // випадкове: cherry_sapling, stick
        registry.add("minecraft:pale_oak_leaves", {PERSISTENT_BIT, UPDATE_BIT}, Mineable{0.2f},
                     Loot{});  // випадкове: pale_oak_sapling, stick
        registry.add("minecraft:azalea_leaves", {PERSISTENT_BIT, UPDATE_BIT}, Mineable{0.2f},
                     Loot{});  // випадкове: azalea, stick
        registry.add("minecraft:azalea_leaves_flowered", {PERSISTENT_BIT, UPDATE_BIT}, Mineable{0.2f},
                     Loot{});  // випадкове: flowering_azalea, stick

        // sapling
        registry.add("minecraft:oak_sapling", {AGE_BIT}, Mineable{0.f}, Collision{false});
        registry.add("minecraft:spruce_sapling", {AGE_BIT}, Mineable{0.f}, Collision{false});
        registry.add("minecraft:birch_sapling", {AGE_BIT}, Mineable{0.f}, Collision{false});
        registry.add("minecraft:jungle_sapling", {AGE_BIT}, Mineable{0.f}, Collision{false});
        registry.add("minecraft:acacia_sapling", {AGE_BIT}, Mineable{0.f}, Collision{false});
        registry.add("minecraft:dark_oak_sapling", {AGE_BIT}, Mineable{0.f}, Collision{false});
        registry.add("minecraft:mangrove_propagule", {HANGING, PROPAGULE_STAGE}, Mineable{0.f}, Collision{false});
        registry.add("minecraft:poplar_sapling", {AGE_BIT}, Mineable{0.f}, Collision{false});
        registry.add("minecraft:cherry_sapling", {AGE_BIT}, Mineable{0.f}, Collision{false});
        registry.add("minecraft:pale_oak_sapling", {AGE_BIT}, Mineable{0.f}, Collision{false});

        registry.add("minecraft:bee_nest", {DIRECTION_3, HONEY_LEVEL}, Mineable{0.3f}, Loot{});

        // crop
        registry.add("minecraft:wheat", {GROWTH_7}, Mineable{0.f}, Collision{false});
        registry.add("minecraft:beetroot", {GROWTH_7}, Mineable{0.f}, Collision{false});
        registry.add("minecraft:melon_block", Mineable{1.f}, Loot{"minecraft:melon_slice"});
        registry.add("minecraft:pumpkin", {CARDINAL_DIRECTION}, Mineable{1.f});

        registry.add("minecraft:carved_pumpkin", {CARDINAL_DIRECTION}, Mineable{1.f});
        registry.add("minecraft:lit_pumpkin", {CARDINAL_DIRECTION}, Mineable{1.f});
        registry.add("minecraft:resin_clump", {MULTI_FACE_DIRECTION_BITS}, Mineable{0.f}, Collision{false});

        // grass
        registry.add("minecraft:fern", Mineable{0.f}, Loot{"minecraft:wheat_seeds"}, Collision{false});
        registry.add("minecraft:large_fern", {UPPER_BLOCK_BIT}, Mineable{0.f}, Loot{"minecraft:wheat_seeds"},
                     Collision{false});
        registry.add("minecraft:short_grass", Mineable{0.f}, Loot{"minecraft:wheat_seeds"}, Collision{false});
        registry.add("minecraft:tall_grass", {UPPER_BLOCK_BIT}, Mineable{0.f}, Loot{"minecraft:wheat_seeds"},
                     Collision{false});
        registry.add("minecraft:short_dry_grass", Mineable{0.f}, Loot{}, Collision{false});
        registry.add("minecraft:tall_dry_grass", Mineable{0.f}, Loot{}, Collision{false});
        registry.add("minecraft:bush", Mineable{0.f}, Loot{}, Collision{false});
        registry.add("minecraft:nether_sprouts", Mineable{0.f}, Loot{}, Collision{false});
        registry.add("minecraft:red_shrub", Mineable{0.f}, Collision{false});

        // coral_decorations
        registry.add("minecraft:fire_coral", Mineable{0.f}, Loot{}, Collision{false});
        registry.add("minecraft:brain_coral", Mineable{0.f}, Loot{}, Collision{false});
        registry.add("minecraft:bubble_coral", Mineable{0.f}, Loot{}, Collision{false});
        registry.add("minecraft:tube_coral", Mineable{0.f}, Loot{}, Collision{false});
        registry.add("minecraft:horn_coral", Mineable{0.f}, Loot{}, Collision{false});
        registry.add("minecraft:dead_fire_coral", Mineable{0.f}, Loot{}, Collision{false});
        registry.add("minecraft:dead_brain_coral", Mineable{0.f}, Loot{}, Collision{false});
        registry.add("minecraft:dead_bubble_coral", Mineable{0.f}, Loot{}, Collision{false});
        registry.add("minecraft:dead_tube_coral", Mineable{0.f}, Loot{}, Collision{false});
        registry.add("minecraft:dead_horn_coral", Mineable{0.f}, Loot{}, Collision{false});
        registry.add("minecraft:fire_coral_fan", {CORAL_FAN_DIRECTION}, Mineable{0.f}, Loot{}, Collision{false});
        registry.add("minecraft:brain_coral_fan", {CORAL_FAN_DIRECTION}, Mineable{0.f}, Loot{}, Collision{false});
        registry.add("minecraft:bubble_coral_fan", {CORAL_FAN_DIRECTION}, Mineable{0.f}, Loot{}, Collision{false});
        registry.add("minecraft:tube_coral_fan", {CORAL_FAN_DIRECTION}, Mineable{0.f}, Loot{}, Collision{false});
        registry.add("minecraft:horn_coral_fan", {CORAL_FAN_DIRECTION}, Mineable{0.f}, Loot{}, Collision{false});
        registry.add("minecraft:dead_fire_coral_fan", {CORAL_FAN_DIRECTION}, Mineable{0.f}, Loot{}, Collision{false});
        registry.add("minecraft:dead_brain_coral_fan", {CORAL_FAN_DIRECTION}, Mineable{0.f}, Loot{}, Collision{false});
        registry.add("minecraft:dead_bubble_coral_fan", {CORAL_FAN_DIRECTION}, Mineable{0.f}, Loot{}, Collision{false});
        registry.add("minecraft:dead_tube_coral_fan", {CORAL_FAN_DIRECTION}, Mineable{0.f}, Loot{}, Collision{false});
        registry.add("minecraft:dead_horn_coral_fan", {CORAL_FAN_DIRECTION}, Mineable{0.f}, Loot{}, Collision{false});

        // flower
        registry.add("minecraft:crimson_roots", Mineable{0.f}, Collision{false});
        registry.add("minecraft:warped_roots", Mineable{0.f}, Collision{false});
        registry.add("minecraft:dandelion", Mineable{0.f}, Collision{false});
        registry.add("minecraft:golden_dandelion", Mineable{0.f}, Collision{false});
        registry.add("minecraft:poppy", Mineable{0.f}, Collision{false});
        registry.add("minecraft:blue_orchid", Mineable{0.f}, Collision{false});
        registry.add("minecraft:allium", Mineable{0.f}, Collision{false});
        registry.add("minecraft:azure_bluet", Mineable{0.f}, Collision{false});
        registry.add("minecraft:red_tulip", Mineable{0.f}, Collision{false});
        registry.add("minecraft:orange_tulip", Mineable{0.f}, Collision{false});
        registry.add("minecraft:white_tulip", Mineable{0.f}, Collision{false});
        registry.add("minecraft:pink_tulip", Mineable{0.f}, Collision{false});
        registry.add("minecraft:oxeye_daisy", Mineable{0.f}, Collision{false});
        registry.add("minecraft:cornflower", Mineable{0.f}, Collision{false});
        registry.add("minecraft:lily_of_the_valley", Mineable{0.f}, Collision{false});
        registry.add("minecraft:sunflower", {UPPER_BLOCK_BIT}, Mineable{0.f}, Collision{false});
        registry.add("minecraft:lilac", {UPPER_BLOCK_BIT}, Mineable{0.f}, Collision{false});
        registry.add("minecraft:rose_bush", {UPPER_BLOCK_BIT}, Mineable{0.f}, Collision{false});
        registry.add("minecraft:peony", {UPPER_BLOCK_BIT}, Mineable{0.f}, Collision{false});
        registry.add("minecraft:pitcher_plant", {UPPER_BLOCK_BIT}, Mineable{0.f}, Collision{false});
        registry.add("minecraft:pink_petals", {GROWTH_7, CARDINAL_DIRECTION}, Mineable{0.f}, Collision{false});
        registry.add("minecraft:wildflowers", {GROWTH_7, CARDINAL_DIRECTION}, Mineable{0.f}, Collision{false});
        registry.add("minecraft:wither_rose", Mineable{0.f}, Collision{false});
        registry.add("minecraft:torchflower", Mineable{0.f}, Collision{false});
        registry.add("minecraft:cactus_flower", Mineable{0.f}, Collision{false});
        registry.add("minecraft:closed_eyeblossom", Mineable{0.f}, Collision{false});
        registry.add("minecraft:open_eyeblossom", Mineable{0.f}, Collision{false});

        registry.add("minecraft:vine", {VINE_DIRECTION_BITS}, Mineable{0.2f}, Loot{}, Collision{false});
        registry.add("minecraft:weeping_vines", {WEEPING_VINES_AGE}, Mineable{0.f}, Collision{false});
        registry.add("minecraft:twisting_vines", {TWISTING_VINES_AGE}, Mineable{0.f}, Collision{false});
        registry.add("minecraft:waterlily", Mineable{0.f});
        registry.add("minecraft:seagrass", {SEA_GRASS_TYPE}, Mineable{0.f}, Loot{}, Collision{false});
        registry.add("minecraft:kelp", {KELP_AGE}, Mineable{0.f}, Collision{false});
        registry.add("minecraft:deadbush", Mineable{0.f}, Loot{"minecraft:stick"}, Collision{false});
        registry.add("minecraft:bamboo", {AGE_BIT, BAMBOO_LEAF_SIZE, BAMBOO_STALK_THICKNESS}, Mineable{1.f});
        registry.add("minecraft:snow", Mineable{0.2f, false}, Loot{"minecraft:snowball"});
        registry.add("minecraft:ice", Mineable{0.5f}, Loot{});
        registry.add("minecraft:packed_ice", Mineable{0.5f}, Loot{});
        registry.add("minecraft:blue_ice", Mineable{2.8f}, Loot{});
        registry.add("minecraft:icicle", {ATTACHED_BIT, DRIPSTONE_THICKNESS, HANGING}, Mineable{0.5f}, Loot{});
        registry.add("minecraft:ice_crystal", {BLOCK_FACE}, Mineable{1.5f}, Loot{});
        registry.add("minecraft:snow_layer", {COVERED_BIT, HEIGHT}, Mineable{0.1f, false}, Loot{"minecraft:snowball"},
                     Collision{false});
        registry.add("minecraft:pointed_dripstone", {DRIPSTONE_THICKNESS, HANGING}, Mineable{1.5f});
        registry.add("minecraft:dripstone_block", Mineable{1.5f, false});
        registry.add("minecraft:leaf_litter", {GROWTH_7, CARDINAL_DIRECTION}, Mineable{0.f}, Collision{false});
        registry.add("minecraft:moss_carpet", Mineable{0.1f});
        registry.add("minecraft:moss_block", Mineable{0.1f});
        registry.add("minecraft:pale_moss_carpet",
                     {PALE_MOSS_CARPET_SIDE_EAST, PALE_MOSS_CARPET_SIDE_NORTH, PALE_MOSS_CARPET_SIDE_SOUTH,
                      PALE_MOSS_CARPET_SIDE_WEST, UPPER_BLOCK_BIT},
                     Mineable{0.1f});
        registry.add("minecraft:pale_moss_block", Mineable{0.1f});
        registry.add("minecraft:pale_hanging_moss", {TIP}, Mineable{0.f}, Loot{}, Collision{false});
        registry.add("minecraft:hanging_roots", Mineable{0.f}, Loot{}, Collision{false});
        registry.add("minecraft:mangrove_roots", Mineable{0.7f});
        registry.add("minecraft:muddy_mangrove_roots", {PILLAR_AXIS}, Mineable{0.7f});
        registry.add("minecraft:big_dripleaf", {BIG_DRIPLEAF_HEAD, BIG_DRIPLEAF_TILT, CARDINAL_DIRECTION},
                     Mineable{0.1f});
        registry.add("minecraft:small_dripleaf_block", {CARDINAL_DIRECTION, UPPER_BLOCK_BIT}, Mineable{0.f}, Loot{},
                     Collision{false});
        registry.add("minecraft:spore_blossom", Mineable{0.f}, Collision{false});
        registry.add("minecraft:firefly_bush", Mineable{0.f}, Collision{false});
        registry.add("minecraft:azalea", Mineable{0.f});
        registry.add("minecraft:flowering_azalea", Mineable{0.f});
        registry.add("minecraft:glow_lichen", {MULTI_FACE_DIRECTION_BITS}, Mineable{0.2f}, Loot{}, Collision{false});
        registry.add("minecraft:amethyst_block", Mineable{1.5f, false});
        registry.add("minecraft:budding_amethyst", Mineable{1.5f, false}, Loot{});
        registry.add("minecraft:amethyst_cluster", {BLOCK_FACE}, Mineable{1.5f}, Loot{"minecraft:amethyst_shard"});
        registry.add("minecraft:large_amethyst_bud", {BLOCK_FACE}, Mineable{1.5f}, Loot{});
        registry.add("minecraft:medium_amethyst_bud", {BLOCK_FACE}, Mineable{1.5f}, Loot{});
        registry.add("minecraft:small_amethyst_bud", {BLOCK_FACE}, Mineable{1.5f}, Loot{});
        registry.add("minecraft:sulfur_spike", {DRIPSTONE_THICKNESS, HANGING}, Mineable{1.5f});

        // mushroom
        registry.add("minecraft:brown_mushroom", Mineable{0.f}, Collision{false});
        registry.add("minecraft:red_mushroom", Mineable{0.f}, Collision{false});
        registry.add("minecraft:crimson_fungus", Mineable{0.f}, Collision{false});
        registry.add("minecraft:warped_fungus", Mineable{0.f}, Collision{false});
        registry.add("minecraft:brown_mushroom_block", {HUGE_MUSHROOM_BITS}, Mineable{0.2f},
                     Loot{"minecraft:brown_mushroom"});
        registry.add("minecraft:red_mushroom_block", {HUGE_MUSHROOM_BITS}, Mineable{0.2f},
                     Loot{"minecraft:red_mushroom"});
        registry.add("minecraft:mushroom_stem", {HUGE_MUSHROOM_BITS}, Mineable{0.2f}, Loot{});
        registry.add("minecraft:shelf_mushroom", {GROWTH_1, CARDINAL_DIRECTION}, Mineable{0.f});

        registry.add("minecraft:web", Mineable{4.f, false}, Loot{"minecraft:string"}, Collision{false});
        registry.add("minecraft:mob_spawner", Mineable{5.f, false}, Loot{});
        registry.add("minecraft:trial_spawner", {OMINOUS, TRIAL_SPAWNER_STATE}, Mineable{50.f}, Loot{});
        registry.add("minecraft:vault", {CARDINAL_DIRECTION, OMINOUS, VAULT_STATE}, Mineable{50.f}, Loot{});
        registry.add("minecraft:creaking_heart", {CREAKING_HEART_STATE, NATURAL, PILLAR_AXIS}, Mineable{10.f},
                     Loot{"minecraft:resin_clump"});
        registry.add("minecraft:end_portal_frame", {END_PORTAL_EYE_BIT, CARDINAL_DIRECTION});

        // monsterStoneEgg
        registry.add("minecraft:infested_stone", Mineable{0.75f}, Loot{});
        registry.add("minecraft:infested_cobblestone", Mineable{1.f}, Loot{});
        registry.add("minecraft:infested_stone_bricks", Mineable{0.75f}, Loot{});
        registry.add("minecraft:infested_mossy_stone_bricks", Mineable{0.75f}, Loot{});
        registry.add("minecraft:infested_cracked_stone_bricks", Mineable{0.75f}, Loot{});
        registry.add("minecraft:infested_chiseled_stone_bricks", Mineable{0.75f}, Loot{});
        registry.add("minecraft:infested_deepslate", {PILLAR_AXIS}, Mineable{1.5f}, Loot{});

        registry.add("minecraft:dragon_egg", Mineable{3.f});
        registry.add("minecraft:turtle_egg", {CRACKED_STATE, TURTLE_EGG_COUNT}, Mineable{0.5f}, Loot{});
        registry.add("minecraft:sniffer_egg", {CRACKED_STATE}, Mineable{0.5f});
        registry.add("minecraft:dried_ghast", {CARDINAL_DIRECTION, REHYDRATION_LEVEL}, Mineable{0.f});
        registry.add("minecraft:frog_spawn", Mineable{0.f}, Loot{}, Collision{false});
        registry.add("minecraft:pearlescent_froglight", {PILLAR_AXIS}, Mineable{0.3f});
        registry.add("minecraft:verdant_froglight", {PILLAR_AXIS}, Mineable{0.3f});
        registry.add("minecraft:ochre_froglight", {PILLAR_AXIS}, Mineable{0.3f});

        registry.add("minecraft:obsidian", Mineable{35.f, false});
        registry.add("minecraft:crying_obsidian", Mineable{35.f, false});
        registry.add("minecraft:bedrock", {INFINIBURN_BIT});
        registry.add("minecraft:soul_sand", Mineable{0.5f});
        registry.add("minecraft:magma", Mineable{0.5f, false});
        registry.add("minecraft:nether_wart", {AGE_3}, Mineable{0.f}, Collision{false});
        registry.add("minecraft:end_stone", Mineable{3.f, false});
        registry.add("minecraft:chorus_flower", {AGE_5}, Mineable{0.4f});
        registry.add(
                "minecraft:chorus_plant",
                {CONNECTION_DOWN, CONNECTION_EAST, CONNECTION_NORTH, CONNECTION_SOUTH, CONNECTION_UP, CONNECTION_WEST},
                Mineable{0.4f}, Loot{"minecraft:chorus_fruit"});
        registry.add("minecraft:sponge", Mineable{0.6f});
        registry.add("minecraft:wet_sponge", Mineable{0.6f});

        // coral
        registry.add("minecraft:tube_coral_block", Mineable{1.5f, false}, Loot{"minecraft:dead_tube_coral_block"});
        registry.add("minecraft:brain_coral_block", Mineable{1.5f, false}, Loot{"minecraft:dead_brain_coral_block"});
        registry.add("minecraft:bubble_coral_block", Mineable{1.5f, false}, Loot{"minecraft:dead_bubble_coral_block"});
        registry.add("minecraft:fire_coral_block", Mineable{1.5f, false}, Loot{"minecraft:dead_fire_coral_block"});
        registry.add("minecraft:horn_coral_block", Mineable{1.5f, false}, Loot{"minecraft:dead_horn_coral_block"});
        registry.add("minecraft:dead_tube_coral_block", Mineable{1.5f, false});
        registry.add("minecraft:dead_brain_coral_block", Mineable{1.5f, false});
        registry.add("minecraft:dead_bubble_coral_block", Mineable{1.5f, false});
        registry.add("minecraft:dead_fire_coral_block", Mineable{1.5f, false});
        registry.add("minecraft:dead_horn_coral_block", Mineable{1.5f, false});

        // sculk
        registry.add("minecraft:sculk", Mineable{0.2f}, Loot{});
        registry.add("minecraft:sculk_vein", {MULTI_FACE_DIRECTION_BITS}, Mineable{0.2f}, Loot{}, Collision{false});
        registry.add("minecraft:sculk_catalyst", {BLOOM}, Mineable{3.f}, Loot{});
        registry.add("minecraft:sculk_shrieker", {ACTIVE, CAN_SUMMON}, Mineable{3.f}, Loot{});
        registry.add("minecraft:sculk_sensor", {SCULK_SENSOR_PHASE}, Mineable{1.5f}, Loot{});
        registry.add("minecraft:calibrated_sculk_sensor", {CARDINAL_DIRECTION, SCULK_SENSOR_PHASE}, Mineable{1.5f},
                     Loot{});

        registry.add("minecraft:reinforced_deepslate", Mineable{55.f}, Loot{});
    }
}  // namespace gc::world
