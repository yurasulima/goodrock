#pragma once

#include <cstdint>
#include <optional>

#include "world/BlockStorage.hpp"

// Двері це два блоки одного виду, один над одним. Верхній має upper_block_bit,
// решта властивостей у половин однакова
namespace gc::game {
    // y другої половини; порожньо, якщо тут не двері або половина лишилася сама
    std::optional<int> otherHalf(const world::BlockStorage& blocks, int x, int y, int z);

    // Ставить обидві половини, x y z це нижня. false і жодних змін, якщо немає місця або міцної підлоги
    bool placeDoor(world::BlockStorage& blocks, int x, int y, int z, const world::Block& door, float yaw);
}  // namespace gc::game
