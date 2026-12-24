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
            for (const char c: s) {
                byte(static_cast<std::uint8_t>(c));
            }
        };
        const auto tag = [&](std::uint32_t type, std::string_view key) {
            byte(type);
            string(key);
        };

        tag(10, ""); // root compound
        tag(8, "name");
        string(name);
        tag(10, "states");
        std::string_view previous;
        for (const auto &[key, value]: states) {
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
        byte(0); // end states
        byte(0); // end root
        return static_cast<std::int32_t>(hash);
    }



    struct Block {
        std::string_view name;
        std::int32_t hash;
        bool solid = true; // чи можна на ньому стояти
    };

    namespace blocks {
        inline constexpr Block AIR{.name = "minecraft:air", .hash = blockHash("minecraft:air"), .solid = false};
        inline constexpr Block STONE{.name = "minecraft:stone", .hash = blockHash("minecraft:stone")};
        inline constexpr Block DIRT{.name = "minecraft:dirt", .hash = blockHash("minecraft:dirt")};
        inline constexpr Block GRASS{.name = "minecraft:grass_block", .hash = blockHash("minecraft:grass_block")};
        inline constexpr Block SAND{.name = "minecraft:sand", .hash = blockHash("minecraft:sand")};
        inline constexpr Block BEDROCK{
            .name = "minecraft:bedrock",
            .hash = blockHash("minecraft:bedrock", {{.key = "infiniburn_bit", .value = false}})
        };
        inline constexpr Block WATER{
            .name = "minecraft:water", .hash = blockHash("minecraft:water", {{.key = "liquid_depth", .value = 0}}),
            .solid = false
        };
        inline constexpr Block COBBLESTONE{.name = "minecraft:cobblestone", .hash = blockHash("minecraft:cobblestone")};
        inline constexpr Block OAK_PLANKS{.name = "minecraft:oak_planks", .hash = blockHash("minecraft:oak_planks")};
        inline constexpr Block GLASS{.name = "minecraft:glass", .hash = blockHash("minecraft:glass")};
        inline constexpr Block OAK_LOG{
            .name = "minecraft:oak_log", .hash = blockHash("minecraft:oak_log", {{.key = "pillar_axis", .value = "y"}})
        };
        // новий блок треба дописати і сюди
        inline constexpr std::array ALL{AIR, STONE, DIRT, GRASS, SAND, BEDROCK, WATER,
                                        COBBLESTONE, OAK_PLANKS, GLASS, OAK_LOG};
    }

    constexpr std::int32_t airBlock() { return blocks::AIR.hash; }

    // nullptr, якщо такого блока немає в реєстрі
    const Block *findBlock(std::int32_t hash);

    // невідомий блок вважаємо твердим
    bool isSolid(std::int32_t hash);
}
