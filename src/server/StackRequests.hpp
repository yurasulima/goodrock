#pragma once

#include "game/Inventory.hpp"
#include "protocol/packets/ItemStackRequestPacket.hpp"
#include "protocol/packets/ItemStackResponsePacket.hpp"

namespace gc::server {
    // виконує запит цілком або не чіпає інвентар зовсім
    protocol::StackResponse applyRequest(game::Inventory& inventory, const protocol::StackRequest& request,
                                         bool creative);
}  // namespace gc::server
