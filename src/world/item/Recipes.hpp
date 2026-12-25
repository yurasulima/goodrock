#pragma once

#include <array>
#include <cstdint>

#include "Items.hpp"

namespace gc::world {
    struct Recipe {
        std::int16_t output;  // номер предмета, який вийде
        int count;            // скільки їх вийде
        int width;
        int height;
        std::array<std::int16_t, 9> input;  // рядок за рядком, 0: порожня клітинка
    };

    // Номер рецепта для клієнта: його місце в списку, з одиниці.
    // Дошки різного дерева поки не змішуються, тому для кожних свій рецепт.
    inline constexpr std::array RECIPES = [] {
        constexpr auto LOG = itemId("minecraft:oak_log");
        constexpr auto OAK = itemId("minecraft:oak_planks");
        constexpr auto BIRCH = itemId("minecraft:birch_planks");
        constexpr auto SPRUCE = itemId("minecraft:spruce_planks");
        constexpr auto STICK = itemId("minecraft:stick");
        constexpr auto TABLE = itemId("minecraft:crafting_table");
        constexpr auto STONE = itemId("minecraft:stone");
        constexpr auto STONE_BRICKS = itemId("minecraft:stone_bricks");

        return std::array{
                Recipe{.output = OAK, .count = 4, .width = 1, .height = 1, .input = {LOG}},

                Recipe{.output = STICK, .count = 4, .width = 1, .height = 2, .input = {OAK, OAK}},
                Recipe{.output = STICK, .count = 4, .width = 1, .height = 2, .input = {BIRCH, BIRCH}},
                Recipe{.output = STICK, .count = 4, .width = 1, .height = 2, .input = {SPRUCE, SPRUCE}},

                Recipe{.output = TABLE, .count = 1, .width = 2, .height = 2, .input = {OAK, OAK, OAK, OAK}},
                Recipe{.output = TABLE, .count = 1, .width = 2, .height = 2, .input = {BIRCH, BIRCH, BIRCH, BIRCH}},
                Recipe{.output = TABLE, .count = 1, .width = 2, .height = 2, .input = {SPRUCE, SPRUCE, SPRUCE, SPRUCE}},

                Recipe{.output = STONE_BRICKS,
                       .count = 4,
                       .width = 2,
                       .height = 2,
                       .input = {STONE, STONE, STONE, STONE}},
        };
    }();
}  // namespace gc::world
