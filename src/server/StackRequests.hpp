#pragma once

#include "game/Inventory.hpp"
#include "protocol/packets/ItemStackRequestPacket.hpp"
#include "protocol/packets/ItemStackResponsePacket.hpp"
#include <span>
namespace gc::server {
    inline constexpr std::uint8_t CHEST_CONTAINER = 7;  // так клієнт називає слоти скрині

    // Виконує запит цілком або не чіпає нічого.
    // chest: слоти відкритої скрині, порожньо, якщо її немає
    protocol::StackResponse applyRequest(game::Inventory& inventory, const protocol::StackRequest& request,
                                         bool creative, std::span<world::ItemStack* const> chest = {});
}  // namespace gc::server
