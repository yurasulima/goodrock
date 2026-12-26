#pragma once

#include <cstdint>
#include <optional>
#include <string_view>
#include <vector>

#include "protocol/packets/BlockActorDataPacket.hpp"
#include "world/Chunk.hpp"

namespace gc::server {
    // як клієнт зве ці дані: "Chest"
    std::string_view nameOf(const world::BlockEntity& entity);

    // де друга половина скрині, що стоїть на x z; порожньо, якщо скриня звичайна
    std::optional<protocol::ChestPair> pairFor(const world::BlockEntity& entity, int x, int z);

    std::vector<std::uint8_t> encodeChunk(const world::Chunk& chunk, int cx = 0, int cz = 0);
    // готові байти плоского чанка, рахуються один раз
    const std::vector<std::uint8_t>& flatChunkPayload();
}  // namespace gc::server
