#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "protocol/packets/BlockActorDataPacket.hpp"
#include "world/Chunk.hpp"

namespace gc::server {
    // як клієнт зве ці дані: "Chest"
    std::string_view nameOf(const world::BlockEntity& entity);

    // де друга половина скрині, що стоїть на x z; порожньо, якщо скриня звичайна
    std::optional<protocol::ChestPair> pairFor(const world::BlockEntity& entity, int x, int z);

    // що видно в рамці; порожньо, якщо це не рамка або в ній нічого немає
    std::optional<protocol::FramedItem> framedIn(const world::BlockEntity& entity);

    // що написано на табличці; порожньо, якщо це не табличка
    std::optional<std::string> textOf(const world::BlockEntity& entity);

    std::vector<std::uint8_t> encodeChunk(const world::Chunk& chunk, int cx = 0, int cz = 0);
    // готові байти плоского чанка, рахуються один раз
    const std::vector<std::uint8_t>& flatChunkPayload();
}  // namespace gc::server
