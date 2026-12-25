#pragma once

#include <array>
#include <cstdint>
#include <initializer_list>
#include <stdexcept>
#include <string_view>
#include <variant>

namespace gc::world {
    struct BlockState {
        std::string_view key;
        std::variant<bool, std::int32_t, std::string_view> value;
    };

    constexpr std::int32_t blockHash(std::string_view name, std::initializer_list<BlockState> states = {}) {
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

    struct Block {
        std::string_view name;
        std::int32_t hash;
        bool solid = true;      // чи можна на ньому стояти
        float hardness = -1.f;  // скільки копати; від'ємна: зламати не можна
        bool byHand = true;     // false: рукою довго, і нічого не випаде
    };

    // звичайний твердий блок без станів
    constexpr Block simple(std::string_view name, float hardness, bool byHand = true) {
        return {.name = name, .hash = blockHash(name), .hardness = hardness, .byHand = byHand};
    }

    namespace blocks {
        inline constexpr Block AIR{.name = "minecraft:air", .hash = blockHash("minecraft:air"), .solid = false};
        inline constexpr Block BEDROCK{
                .name = "minecraft:bedrock",
                .hash = blockHash("minecraft:bedrock", {{.key = "infiniburn_bit", .value = false}})};
        inline constexpr Block WATER{.name = "minecraft:water",
                                     .hash = blockHash("minecraft:water", {{.key = "liquid_depth", .value = 0}}),
                                     .solid = false};
        inline constexpr Block OAK_LOG{.name = "minecraft:oak_log",
                                       .hash = blockHash("minecraft:oak_log", {{.key = "pillar_axis", .value = "y"}}),
                                       .hardness = 2.f};

        inline constexpr Block STONE = simple("minecraft:stone", 1.5f, false);
        inline constexpr Block DIRT = simple("minecraft:dirt", 0.5f);
        inline constexpr Block GRASS = simple("minecraft:grass_block", 0.6f);
        inline constexpr Block SAND = simple("minecraft:sand", 0.5f);
        inline constexpr Block COBBLESTONE = simple("minecraft:cobblestone", 2.f, false);
        inline constexpr Block OAK_PLANKS = simple("minecraft:oak_planks", 2.f);
        inline constexpr Block GLASS = simple("minecraft:glass", 0.3f);
        inline constexpr Block STONE_BRICKS = simple("minecraft:stone_bricks", 1.5f, false);
        inline constexpr Block BRICKS = simple("minecraft:brick_block", 2.f, false);
        inline constexpr Block SMOOTH_STONE = simple("minecraft:smooth_stone", 2.f, false);
        inline constexpr Block MOSSY_COBBLESTONE = simple("minecraft:mossy_cobblestone", 2.f, false);
        inline constexpr Block BIRCH_PLANKS = simple("minecraft:birch_planks", 2.f);
        inline constexpr Block SPRUCE_PLANKS = simple("minecraft:spruce_planks", 2.f);
        inline constexpr Block BOOKSHELF = simple("minecraft:bookshelf", 1.5f);
        inline constexpr Block WHITE_WOOL = simple("minecraft:white_wool", 0.8f);
        inline constexpr Block RED_WOOL = simple("minecraft:red_wool", 0.8f);
        inline constexpr Block BLUE_WOOL = simple("minecraft:blue_wool", 0.8f);
        inline constexpr Block GOLD_BLOCK = simple("minecraft:gold_block", 3.f, false);
        inline constexpr Block IRON_BLOCK = simple("minecraft:iron_block", 5.f, false);
        inline constexpr Block DIAMOND_BLOCK = simple("minecraft:diamond_block", 5.f, false);
        inline constexpr Block GLOWSTONE = simple("minecraft:glowstone", 0.3f);
        inline constexpr Block SEA_LANTERN = simple("minecraft:sea_lantern", 0.3f);
        inline constexpr Block GRAVEL = simple("minecraft:gravel", 0.6f);
        inline constexpr Block CLAY = simple("minecraft:clay", 0.6f);
        inline constexpr Block SNOW = simple("minecraft:snow", 0.2f);
        inline constexpr Block OBSIDIAN = simple("minecraft:obsidian", 35.f, false);
        inline constexpr Block NETHERRACK = simple("minecraft:netherrack", 0.4f, false);
        inline constexpr Block CRAFTING_TABLE = simple("minecraft:crafting_table", 2.5f);

        // новий блок треба дописати і сюди
        inline constexpr std::array ALL{
                AIR,          STONE,          DIRT,        GRASS,         SAND,
                BEDROCK,      WATER,          COBBLESTONE, OAK_PLANKS,    GLASS,
                OAK_LOG,      STONE_BRICKS,   BRICKS,      SMOOTH_STONE,  MOSSY_COBBLESTONE,
                BIRCH_PLANKS, SPRUCE_PLANKS,  BOOKSHELF,   WHITE_WOOL,    RED_WOOL,
                BLUE_WOOL,    GOLD_BLOCK,     IRON_BLOCK,  DIAMOND_BLOCK, GLOWSTONE,
                SEA_LANTERN,  GRAVEL,         CLAY,        SNOW,          OBSIDIAN,
                NETHERRACK,   CRAFTING_TABLE,
        };
    }  // namespace blocks

    constexpr std::int32_t airBlock() {
        return blocks::AIR.hash;
    }

    // nullptr, якщо такого блока немає в реєстрі
    const Block* findBlock(std::int32_t hash);

    // невідомий блок вважаємо твердим
    bool isSolid(std::int32_t hash);
}  // namespace gc::world
