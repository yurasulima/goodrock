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
        }

        registry.set("minecraft:iron_sword", MaxStack{1});
        registry.set("minecraft:iron_pickaxe", MaxStack{1}, Tool{ToolKind::PICKAXE, ToolTier::IRON, 6.f},
                     Durability{250});
        registry.set("minecraft:iron_axe", MaxStack{1}, Tool{ToolKind::AXE, ToolTier::IRON, 6.f}, Durability{250});
        registry.set("minecraft:bow", MaxStack{1});
        registry.set("minecraft:elytra", MaxStack{1});
        registry.set("minecraft:iron_shovel", MaxStack{1}, Tool{ToolKind::SHOVEL, ToolTier::IRON, 6.f}, Durability{250});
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
