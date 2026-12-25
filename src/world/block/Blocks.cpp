#include "Blocks.hpp"

#include "BlockRegistry.hpp"

namespace gc::world {
    namespace {
        // Властивості блоків. Перше значення кожної стоїть у стані, який ставить предмет
        constexpr auto CARDINAL_DIRECTION = words("minecraft:cardinal_direction", {"south", "west", "north", "east"});
        constexpr auto DIRECTION = number("direction", 3);
        constexpr auto DOOR_HINGE_BIT = flag("door_hinge_bit");
        constexpr auto INFINIBURN_BIT = flag("infiniburn_bit");
        constexpr auto LIQUID_DEPTH = number("liquid_depth", 15);
        constexpr auto OPEN_BIT = flag("open_bit");
        constexpr auto PILLAR_AXIS = words("pillar_axis", {"y", "x", "z"});
        constexpr auto UPPER_BLOCK_BIT = flag("upper_block_bit");
        constexpr auto UPSIDE_DOWN_BIT = flag("upside_down_bit");
    }  // namespace

    // Решта ванільних блоків з їхніми властивостями чекає в data/blocks.json
    BlockRegistry vanillaBlocks() {
        BlockRegistry registry;

        registry.add("minecraft:air", Collision{false}, Replaceable{});
        registry.add("minecraft:water", {LIQUID_DEPTH}, Collision{false}, Replaceable{});
        registry.add("minecraft:bedrock", {INFINIBURN_BIT});

        // земля й камінь
        registry.add("minecraft:stone", Mineable{1.5f, false}, Loot{"minecraft:cobblestone"});
        registry.add("minecraft:grass_block", Mineable{0.6f}, Loot{"minecraft:dirt"});
        registry.add("minecraft:dirt", Mineable{0.5f});
        registry.add("minecraft:sand", Mineable{0.5f});
        registry.add("minecraft:gravel", Mineable{0.6f});
        registry.add("minecraft:clay", Mineable{0.6f}, Loot{"minecraft:clay_ball"});
        registry.add("minecraft:snow", Mineable{0.2f, false}, Loot{"minecraft:snowball"});
        registry.add("minecraft:obsidian", Mineable{35.f, false});
        registry.add("minecraft:netherrack", Mineable{0.4f, false});

        // дерево
        registry.add("minecraft:oak_log", {PILLAR_AXIS}, Mineable{2.f}, Pillar{});
        registry.add("minecraft:oak_planks", Mineable{2.f});
        registry.add("minecraft:birch_planks", Mineable{2.f});
        registry.add("minecraft:spruce_planks", Mineable{2.f});
        registry.add("minecraft:bookshelf", Mineable{1.5f}, Loot{"minecraft:book"});
        registry.add("minecraft:crafting_table", Mineable{2.5f});
        registry.add("minecraft:wooden_door", {DOOR_HINGE_BIT, CARDINAL_DIRECTION, OPEN_BIT, UPPER_BLOCK_BIT},
                     Mineable{3.f});
        registry.add("minecraft:trapdoor", {DIRECTION, OPEN_BIT, UPSIDE_DOWN_BIT}, Mineable{3.f}, Opens{}, Trapdoor{});

        // будівельні
        registry.add("minecraft:cobblestone", Mineable{2.f, false});
        registry.add("minecraft:mossy_cobblestone", Mineable{2.f, false});
        registry.add("minecraft:stone_bricks", Mineable{1.5f, false});
        registry.add("minecraft:smooth_stone", Mineable{2.f, false});
        registry.add("minecraft:brick_block", Mineable{2.f, false});
        registry.add("minecraft:glass", Mineable{0.3f}, Loot{});
        registry.add("minecraft:white_wool", Mineable{0.8f});
        registry.add("minecraft:red_wool", Mineable{0.8f});
        registry.add("minecraft:blue_wool", Mineable{0.8f});
        registry.add("minecraft:iron_block", Mineable{5.f, false});
        registry.add("minecraft:gold_block", Mineable{3.f, false});
        registry.add("minecraft:diamond_block", Mineable{5.f, false});
        registry.add("minecraft:glowstone", Mineable{0.3f}, Loot{"minecraft:glowstone_dust"});
        registry.add("minecraft:sea_lantern", Mineable{0.3f}, Loot{"minecraft:prismarine_crystals"});

        return registry;
    }
}  // namespace gc::world
