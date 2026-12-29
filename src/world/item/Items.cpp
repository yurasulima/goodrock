#include "Items.hpp"

#include <stdexcept>
#include <string>

namespace gc::world {
    // Предмети, які ядро вже вміє, у порядку креативного меню: ім'я, номер у протоколі, вкладка, компоненти.
    // Решта предметів чекає в data/items.json
    ItemRegistry vanillaItems() {
        ItemRegistry registry;

        registry.add("minecraft:oak_stairs", 53, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:spruce_stairs", 134, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:birch_stairs", 135, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:jungle_stairs", 136, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:acacia_stairs", 163, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:dark_oak_stairs", 164, Category::CONSTRUCTION, Burns{300});
        registry.add("minecraft:stone_stairs", 67, Category::CONSTRUCTION);
        registry.add("minecraft:normal_stone_stairs", -180, Category::CONSTRUCTION);
        registry.add("minecraft:mossy_cobblestone_stairs", -179, Category::CONSTRUCTION);
        registry.add("minecraft:stone_brick_stairs", 109, Category::CONSTRUCTION);
        registry.add("minecraft:brick_stairs", 108, Category::CONSTRUCTION);
        registry.add("minecraft:sandstone_stairs", 128, Category::CONSTRUCTION);
        registry.add("minecraft:cobbled_deepslate_stairs", -381, Category::CONSTRUCTION);


        registry.add("minecraft:bucket", 363, Category::ITEMS, MaxStack{16}, Bucket{});
        registry.add("minecraft:water_bucket", 365, Category::ITEMS, MaxStack{1}, Bucket{"minecraft:water"});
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
        registry.add("minecraft:wooden_door", 362, Category::CONSTRUCTION);
        registry.add("minecraft:spruce_door", 563, Category::CONSTRUCTION);
        registry.add("minecraft:birch_door", 564, Category::CONSTRUCTION);
        registry.add("minecraft:jungle_door", 565, Category::CONSTRUCTION);
        registry.add("minecraft:acacia_door", 566, Category::CONSTRUCTION);
        registry.add("minecraft:dark_oak_door", 567, Category::CONSTRUCTION);
        registry.add("minecraft:mangrove_door", 648, Category::CONSTRUCTION);
        registry.add("minecraft:poplar_door", -1127, Category::CONSTRUCTION);
        registry.add("minecraft:cherry_door", -531, Category::CONSTRUCTION);
        registry.add("minecraft:pale_oak_door", -990, Category::CONSTRUCTION);
        registry.add("minecraft:bamboo_door", -517, Category::CONSTRUCTION);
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

        registry.add("minecraft:trapdoor", 96, Category::CONSTRUCTION);
        registry.add("minecraft:spruce_trapdoor", -149, Category::CONSTRUCTION);
        registry.add("minecraft:birch_trapdoor", -146, Category::CONSTRUCTION);
        registry.add("minecraft:jungle_trapdoor", -148, Category::CONSTRUCTION);
        registry.add("minecraft:acacia_trapdoor", -145, Category::CONSTRUCTION);
        registry.add("minecraft:dark_oak_trapdoor", -147, Category::CONSTRUCTION);
        registry.add("minecraft:mangrove_trapdoor", -496, Category::CONSTRUCTION);
        registry.add("minecraft:poplar_trapdoor", -1139, Category::CONSTRUCTION);
        registry.add("minecraft:cherry_trapdoor", -543, Category::CONSTRUCTION);
        registry.add("minecraft:pale_oak_trapdoor", -1002, Category::CONSTRUCTION);
        registry.add("minecraft:bamboo_trapdoor", -520, Category::CONSTRUCTION);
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
        registry.add("minecraft:chest", 54, Category::ITEMS, Burns{300});
        registry.add("minecraft:furnace", 61, Category::ITEMS);
        registry.add("minecraft:coal", 304, Category::ITEMS, Burns{1600});
        registry.add("minecraft:charcoal", 305, Category::ITEMS, Burns{1600});
        registry.add("minecraft:raw_iron", 516, Category::ITEMS);
        registry.add("minecraft:iron_ingot", 307, Category::ITEMS);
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
        registry.add("minecraft:iron_sword", 309, Category::EQUIPMENT, MaxStack{1});
        registry.add("minecraft:iron_pickaxe", 299, Category::EQUIPMENT, MaxStack{1},
                     Tool{ToolKind::PICKAXE, ToolTier::IRON, 6.f}, Durability{250});
        registry.add("minecraft:bow", 302, Category::EQUIPMENT, MaxStack{1});
        registry.add("minecraft:elytra", 574, Category::EQUIPMENT, MaxStack{1});
        registry.add("minecraft:stick", 323, Category::ITEMS, Burns{100});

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
                     Tool{ToolKind::PICKAXE, ToolTier::DIAMOND, 9.f}, Durability{2031});
        registry.add("minecraft:netherite_axe", 622, Category::EQUIPMENT, MaxStack{1},
                     Tool{ToolKind::AXE, ToolTier::DIAMOND, 9.f}, Durability{2031});
        registry.add("minecraft:netherite_shovel", 620, Category::EQUIPMENT, MaxStack{1},
                     Tool{ToolKind::SHOVEL, ToolTier::DIAMOND, 9.f}, Durability{2031});
        registry.add("minecraft:netherite_hoe", 623, Category::EQUIPMENT, MaxStack{1},
                     Tool{ToolKind::HOE, ToolTier::DIAMOND, 9.f}, Durability{2031});
        registry.add("minecraft:grass_path", 198, Category::NATURE);
        registry.add("minecraft:paper", 389, Category::ITEMS);
        registry.add("minecraft:leather", 384, Category::ITEMS);
        registry.add("minecraft:frame", 524, Category::ITEMS);
        registry.add("minecraft:empty_map", 526, Category::EQUIPMENT);
        // намальована мапа; по одній у слоті, бо всі вони різні
        registry.add("minecraft:filled_map", 423, Category::EQUIPMENT, MaxStack{1}, Hidden{});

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

        // групи для рецептів
        registry.tag("minecraft:planks",
                     {"minecraft:oak_planks", "minecraft:birch_planks", "minecraft:spruce_planks",
                      "minecraft:jungle_planks", "minecraft:acacia_planks", "minecraft:dark_oak_planks"});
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
