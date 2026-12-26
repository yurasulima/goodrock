#pragma once

#include "game/Inventory.hpp"
#include "protocol/packets/ItemStackRequestPacket.hpp"
#include "protocol/packets/ItemStackResponsePacket.hpp"
#include <span>
namespace gc::server {
    // так клієнт називає слоти блоків
    inline constexpr std::uint8_t CHEST_CONTAINER = 7;
    inline constexpr std::uint8_t FURNACE_FUEL = 24;
    inline constexpr std::uint8_t FURNACE_INPUT = 25;
    inline constexpr std::uint8_t FURNACE_OUTPUT = 26;

    // чи цей слот належить відкритому блоку, а не гравцеві
    constexpr bool isStorage(std::uint8_t container) {
        return container == CHEST_CONTAINER || (container >= FURNACE_FUEL && container <= FURNACE_OUTPUT);
    }

    // Виконує запит цілком або не чіпає нічого.
    // storage: слоти відкритого блока (скрині, печі); порожньо, якщо нічого не відкрито
    protocol::StackResponse applyRequest(game::Inventory& inventory, const protocol::StackRequest& request,
                                         bool creative, std::span<world::ItemStack* const> storage = {});
}  // namespace gc::server
