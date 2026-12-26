#include "Items.hpp"

namespace gc::world {
    ItemRegistry vanillaItems() {
        ItemRegistry registry;
        const auto blocks = vanillaBlocks();
        for (const auto& [name, id, category] : VANILLA_ITEMS) {
            registry.add(name, id, category);
            if (const auto* block = blocks.find(name)) {
                registry.set(name, PlacesBlock{block->hash});
            }
            // колоди й кора, зокрема обтесані; стовбури з Незеру не горять
            if (name.ends_with("_log") || name.ends_with("_wood")) {
                registry.set(name, Burns{300});
                registry.tag("minecraft:logs_that_burn", {name});
            }
        }

        registry.set("minecraft:iron_sword", MaxStack{1});
        registry.set("minecraft:iron_pickaxe", MaxStack{1}, Tool{ToolKind::PICKAXE, ToolTier::IRON, 6.f},
                     Durability{250});
        registry.set("minecraft:iron_axe", MaxStack{1}, Tool{ToolKind::AXE, ToolTier::IRON, 6.f}, Durability{250});
        registry.set("minecraft:bow", MaxStack{1});
        registry.set("minecraft:elytra", MaxStack{1});
        registry.set("minecraft:iron_shovel", MaxStack{1}, Tool{ToolKind::SHOVEL, ToolTier::IRON, 6.f}, Durability{250});

        registry.set("minecraft:wooden_pickaxe", MaxStack{1}, Tool{ToolKind::PICKAXE, ToolTier::WOOD, 2.f}, Durability{59});
        registry.set("minecraft:wooden_axe", MaxStack{1}, Tool{ToolKind::AXE, ToolTier::WOOD, 2.f}, Durability{59});
        registry.set("minecraft:wooden_shovel", MaxStack{1}, Tool{ToolKind::SHOVEL, ToolTier::WOOD, 2.f}, Durability{59});
        registry.set("minecraft:stone_pickaxe", MaxStack{1}, Tool{ToolKind::PICKAXE, ToolTier::STONE, 4.f}, Durability{131});
        registry.set("minecraft:stone_axe", MaxStack{1}, Tool{ToolKind::AXE, ToolTier::STONE, 4.f}, Durability{131});
        registry.set("minecraft:stone_shovel", MaxStack{1}, Tool{ToolKind::SHOVEL, ToolTier::STONE, 4.f}, Durability{131});

        // паливо
        registry.set("minecraft:coal", Burns{1600});
        registry.set("minecraft:charcoal", Burns{1600});
        registry.set("minecraft:stick", Burns{100});
        registry.set("minecraft:oak_planks", Burns{300});
        registry.set("minecraft:birch_planks", Burns{300});
        registry.set("minecraft:spruce_planks", Burns{300});
        registry.set("minecraft:jungle_planks", Burns{300});
        registry.set("minecraft:acacia_planks", Burns{300});
        registry.set("minecraft:dark_oak_planks", Burns{300});
        registry.set("minecraft:chest", Burns{300});
        registry.set("minecraft:crafting_table", Burns{300});
        registry.set("minecraft:bookshelf", Burns{300});
        registry.set("minecraft:wooden_pickaxe", Burns{200});
        registry.set("minecraft:wooden_axe", Burns{200});
        registry.set("minecraft:wooden_shovel", Burns{200});
        registry.tag("minecraft:planks", {"minecraft:oak_planks", "minecraft:birch_planks", "minecraft:spruce_planks",
                                          "minecraft:jungle_planks", "minecraft:acacia_planks", "minecraft:dark_oak_planks"});
        registry.tag("minecraft:stone_tool_materials", {"minecraft:cobblestone", "minecraft:cobbled_deepslate"});
        return registry;
    }

    const ItemRegistry& items() {
        static const auto registry = vanillaItems();
        return registry;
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
