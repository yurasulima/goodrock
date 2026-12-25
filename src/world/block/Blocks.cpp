#include "Blocks.hpp"

#include "BlockRegistry.hpp"

namespace gc::world {
    BlockRegistry vanillaBlocks() {
        using namespace blocks;
        BlockRegistry registry;

        registry.add(AIR, Collision{.solid = false});
        registry.add(WATER, Collision{.solid = false});
        registry.add(BEDROCK);
        const auto oakLog = registry.add(OAK_LOG, Mineable{.hardness = 2.f});
        registry.addState(oakLog, blockHash("minecraft:oak_log", {{.key = "pillar_axis", .value = "x"}}));
        registry.addState(oakLog, blockHash("minecraft:oak_log", {{.key = "pillar_axis", .value = "z"}}));

        registry.add(STONE, Mineable{.hardness = 1.5f, .byHand = false});
        registry.add(DIRT, Mineable{.hardness = 0.5f});
        registry.add(GRASS, Mineable{.hardness = 0.6f}, Loot{"minecraft:dirt"});
        registry.add(SAND, Mineable{.hardness = 0.5f});
        registry.add(COBBLESTONE, Mineable{.hardness = 2.f, .byHand = false});
        registry.add(OAK_PLANKS, Mineable{.hardness = 2.f});
        registry.add(GLASS, Mineable{.hardness = 0.3f}, Loot{});
        registry.add(STONE_BRICKS, Mineable{.hardness = 1.5f, .byHand = false});
        registry.add(BRICKS, Mineable{.hardness = 2.f, .byHand = false});
        registry.add(SMOOTH_STONE, Mineable{.hardness = 2.f, .byHand = false});
        registry.add(MOSSY_COBBLESTONE, Mineable{.hardness = 2.f, .byHand = false});
        registry.add(BIRCH_PLANKS, Mineable{.hardness = 2.f});
        registry.add(SPRUCE_PLANKS, Mineable{.hardness = 2.f});
        registry.add(BOOKSHELF, Mineable{.hardness = 1.5f}, Loot{});
        registry.add(WHITE_WOOL, Mineable{.hardness = 0.8f});
        registry.add(RED_WOOL, Mineable{.hardness = 0.8f});
        registry.add(BLUE_WOOL, Mineable{.hardness = 0.8f});
        registry.add(GOLD_BLOCK, Mineable{.hardness = 3.f, .byHand = false});
        registry.add(IRON_BLOCK, Mineable{.hardness = 5.f, .byHand = false});
        registry.add(DIAMOND_BLOCK, Mineable{.hardness = 5.f, .byHand = false});
        registry.add(GLOWSTONE, Mineable{.hardness = 0.3f}, Loot{});
        registry.add(SEA_LANTERN, Mineable{.hardness = 0.3f}, Loot{});
        registry.add(GRAVEL, Mineable{.hardness = 0.6f});
        registry.add(CLAY, Mineable{.hardness = 0.6f}, Loot{});
        registry.add(SNOW, Mineable{.hardness = 0.2f}, Loot{});
        registry.add(OBSIDIAN, Mineable{.hardness = 35.f, .byHand = false});
        registry.add(NETHERRACK, Mineable{.hardness = 0.4f, .byHand = false});
        registry.add(CRAFTING_TABLE, Mineable{.hardness = 2.5f});
        return registry;
    }
}  // namespace gc::world
