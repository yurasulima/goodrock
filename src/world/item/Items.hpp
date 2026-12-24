#pragma once

#include <array>
#include <cstdint>

#include "world/block/Blocks.hpp"

namespace gc::world {
    // предмет, з якого ставиться блок; ім'я в них однакове
    struct Item {
        Block block;
        std::int16_t id;  // номер предмета в протоколі, з ванільного списку
    };

    // те, що лежить у швидких слотах 1..9
    inline constexpr std::array HOTBAR{
        Item{blocks::STONE, 1},
        Item{blocks::COBBLESTONE, 4},
        Item{blocks::DIRT, 3},
        Item{blocks::GRASS, 2},
        Item{blocks::SAND, 12},
        Item{blocks::OAK_LOG, 17},
        Item{blocks::OAK_PLANKS, 5},
        Item{blocks::GLASS, 20},
        Item{blocks::BEDROCK, 7},
    };
    static_assert(HOTBAR.size() == 9);
}