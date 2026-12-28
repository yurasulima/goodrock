#pragma once

#include <array>
#include <string_view>

#include "game/PlayerData.hpp"
#include "world/item/Items.hpp"

namespace gc::test {
    // справжній новачок заходить із порожніми руками, а цьому є що ставити й викидати
    inline game::PlayerData playerWithBlocks() {
        constexpr std::array<std::string_view, game::Inventory::HOTBAR> BLOCKS{
                "minecraft:stone", "minecraft:cobblestone", "minecraft:dirt",
                "minecraft:grass_block", "minecraft:sand", "minecraft:oak_log",
                "minecraft:oak_planks", "minecraft:glass", "minecraft:bedrock"};
        auto player = game::newPlayer();
        for (int slot = 0; slot < game::Inventory::HOTBAR; ++slot) {
            player.inventory.put(slot, world::itemId(BLOCKS.at(static_cast<std::size_t>(slot))), 1);
        }
        return player;
    }
}  // namespace gc::test
