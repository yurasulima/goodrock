#pragma once

#include <cstdint>
#include <initializer_list>
#include <span>
#include <stdexcept>
#include <string_view>
#include <variant>

namespace gc::world {
    struct BlockState {
        std::string_view key;
        std::variant<bool, std::int32_t, std::string_view> value;
    };

    constexpr std::int32_t blockHash(std::string_view name, std::span<const BlockState> states) {
        std::uint32_t hash = 0x811c9dc5;
        const auto byte = [&hash](std::uint32_t v) { hash = (hash ^ (v & 0xff)) * 0x01000193; };
        // рядок NBT: довжина u16, потім байти
        const auto string = [&byte](std::string_view s) {
            byte(static_cast<std::uint32_t>(s.size()));
            byte(static_cast<std::uint32_t>(s.size() >> 8));
            for (const char c : s) {
                byte(static_cast<std::uint8_t>(c));
            }
        };
        const auto tag = [&](std::uint32_t type, std::string_view key) {
            byte(type);
            string(key);
        };

        tag(10, "");  // root compound
        tag(8, "name");
        string(name);
        tag(10, "states");
        std::string_view previous;
        for (const auto& [key, value] : states) {
            if (key <= previous) {
                throw std::invalid_argument("стани мають іти за алфавітом");
            }
            previous = key;
            if (std::holds_alternative<bool>(value)) {
                tag(1, key);
                byte(std::get<bool>(value) ? 1 : 0);
            } else if (std::holds_alternative<std::int32_t>(value)) {
                tag(3, key);
                const auto bits = static_cast<std::uint32_t>(std::get<std::int32_t>(value));
                for (int shift = 0; shift < 32; shift += 8) {
                    byte(bits >> shift);
                }
            } else {
                tag(8, key);
                string(std::get<std::string_view>(value));
            }
        }
        byte(0);  // end states
        byte(0);  // end root
        return static_cast<std::int32_t>(hash);
    }

    constexpr std::int32_t blockHash(std::string_view name, std::initializer_list<BlockState> states = {}) {
        return blockHash(name, std::span{states.begin(), states.size()});
    }

    // ім'я блока й хеш одного з його станів, рахується при компіляції
    struct BlockId {
        std::string_view name;
        std::int32_t hash;
    };

    constexpr BlockId blockId(std::string_view name, std::initializer_list<BlockState> states = {}) {
        return {.name = name, .hash = blockHash(name, states)};
    }

    // листя, що виросло саме, а не поставлене гравцем
    constexpr BlockId leavesId(std::string_view name) {
        return blockId(name, {{.key = "persistent_bit", .value = false}, {.key = "update_bit", .value = false}});
    }

    namespace blocks {
        inline constexpr BlockId SHORT_GRASS = blockId("minecraft:short_grass");
        inline constexpr BlockId AIR = blockId("minecraft:air");
        inline constexpr BlockId BEDROCK = blockId("minecraft:bedrock", {{.key = "infiniburn_bit", .value = false}});
        inline constexpr BlockId WATER = blockId("minecraft:water", {{.key = "liquid_depth", .value = 0}});
        inline constexpr BlockId FLOWING_WATER = blockId("minecraft:flowing_water", {{.key = "liquid_depth", .value = 0}});
        inline constexpr BlockId OAK_LOG = blockId("minecraft:oak_log", {{.key = "pillar_axis", .value = "y"}});
        inline constexpr BlockId BIRCH_LOG = blockId("minecraft:birch_log", {{.key = "pillar_axis", .value = "y"}});
        inline constexpr BlockId SPRUCE_LOG = blockId("minecraft:spruce_log", {{.key = "pillar_axis", .value = "y"}});
        inline constexpr BlockId JUNGLE_LOG = blockId("minecraft:jungle_log", {{.key = "pillar_axis", .value = "y"}});
        inline constexpr BlockId ACACIA_LOG = blockId("minecraft:acacia_log", {{.key = "pillar_axis", .value = "y"}});
        inline constexpr BlockId DARK_OAK_LOG = blockId("minecraft:dark_oak_log", {{.key = "pillar_axis", .value = "y"}});
        inline constexpr BlockId OAK_LEAVES = leavesId("minecraft:oak_leaves");
        inline constexpr BlockId BIRCH_LEAVES = leavesId("minecraft:birch_leaves");
        inline constexpr BlockId SPRUCE_LEAVES = leavesId("minecraft:spruce_leaves");
        inline constexpr BlockId JUNGLE_LEAVES = leavesId("minecraft:jungle_leaves");
        inline constexpr BlockId ACACIA_LEAVES = leavesId("minecraft:acacia_leaves");
        inline constexpr BlockId DARK_OAK_LEAVES = leavesId("minecraft:dark_oak_leaves");
        inline constexpr BlockId COAL_ORE = blockId("minecraft:coal_ore");
        inline constexpr BlockId IRON_ORE = blockId("minecraft:iron_ore");
        inline constexpr BlockId STONE = blockId("minecraft:stone");
        inline constexpr BlockId DIRT = blockId("minecraft:dirt");
        inline constexpr BlockId GRASS = blockId("minecraft:grass_block");
        inline constexpr BlockId SAND = blockId("minecraft:sand");
        inline constexpr BlockId COBBLESTONE = blockId("minecraft:cobblestone");
        inline constexpr BlockId OAK_PLANKS = blockId("minecraft:oak_planks");
        inline constexpr BlockId GLASS = blockId("minecraft:glass");
        inline constexpr BlockId STONE_BRICKS = blockId("minecraft:stone_bricks");
        inline constexpr BlockId BRICKS = blockId("minecraft:brick_block");
        inline constexpr BlockId SMOOTH_STONE = blockId("minecraft:smooth_stone");
        inline constexpr BlockId MOSSY_COBBLESTONE = blockId("minecraft:mossy_cobblestone");
        inline constexpr BlockId BIRCH_PLANKS = blockId("minecraft:birch_planks");
        inline constexpr BlockId SPRUCE_PLANKS = blockId("minecraft:spruce_planks");
        inline constexpr BlockId BOOKSHELF = blockId("minecraft:bookshelf");
        inline constexpr BlockId WHITE_WOOL = blockId("minecraft:white_wool");
        inline constexpr BlockId RED_WOOL = blockId("minecraft:red_wool");
        inline constexpr BlockId BLUE_WOOL = blockId("minecraft:blue_wool");
        inline constexpr BlockId GOLD_BLOCK = blockId("minecraft:gold_block");
        inline constexpr BlockId IRON_BLOCK = blockId("minecraft:iron_block");
        inline constexpr BlockId DIAMOND_BLOCK = blockId("minecraft:diamond_block");
        inline constexpr BlockId GLOWSTONE = blockId("minecraft:glowstone");
        inline constexpr BlockId SEA_LANTERN = blockId("minecraft:sea_lantern");
        inline constexpr BlockId GRAVEL = blockId("minecraft:gravel");
        inline constexpr BlockId CLAY = blockId("minecraft:clay");
        inline constexpr BlockId SNOW = blockId("minecraft:snow");
        inline constexpr BlockId OBSIDIAN = blockId("minecraft:obsidian");
        inline constexpr BlockId NETHERRACK = blockId("minecraft:netherrack");
        inline constexpr BlockId CRAFTING_TABLE = blockId("minecraft:crafting_table");
        inline constexpr BlockId COARSE_DIRT = blockId("minecraft:coarse_dirt");
        inline constexpr BlockId PODZOL = blockId("minecraft:podzol");
        inline constexpr BlockId MYCELIUM = blockId("minecraft:mycelium");
        inline constexpr BlockId RED_SAND = blockId("minecraft:red_sand");
        inline constexpr BlockId SANDSTONE = blockId("minecraft:sandstone");
        inline constexpr BlockId HARDENED_CLAY = blockId("minecraft:hardened_clay");
        inline constexpr BlockId GOLD_ORE = blockId("minecraft:gold_ore");
        inline constexpr BlockId DIAMOND_ORE = blockId("minecraft:diamond_ore");
        inline constexpr BlockId DEEPSLATE_COAL_ORE = blockId("minecraft:deepslate_coal_ore");
        inline constexpr BlockId DEEPSLATE_IRON_ORE = blockId("minecraft:deepslate_iron_ore");
        inline constexpr BlockId DEEPSLATE_GOLD_ORE = blockId("minecraft:deepslate_gold_ore");
        inline constexpr BlockId DEEPSLATE_DIAMOND_ORE = blockId("minecraft:deepslate_diamond_ore");
        inline constexpr BlockId DEEPSLATE = blockId("minecraft:deepslate", {{.key = "pillar_axis", .value = "y"}});
    }  // namespace blocks

    constexpr std::int32_t airBlock() {
        return blocks::AIR.hash;
    }
}  // namespace gc::world
