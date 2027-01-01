#pragma once

#include <cstdint>
#include <optional>

#include "World.hpp"
#include "core/Types.hpp"

// Ліжко це два блоки одного виду, один за одним. Узголів'я має head_piece_bit, direction у половин однаковий
namespace gc::game {
    // чи можна о цій порі заснути
    bool isBedtime(std::int64_t time);

    // де буде узголів'я, якщо ноги в at, а гравець дивиться туди, куди каже yaw
    core::BlockPos headFor(core::BlockPos at, float yaw);

    // друга половина; порожньо, якщо тут не ліжко або половина лишилася сама
    std::optional<core::BlockPos> otherBedHalf(const world::BlockStorage& blocks, core::BlockPos at);

    // узголів'я ліжка, хоч би по якій половині клацнули; порожньо, якщо цілого ліжка тут немає
    std::optional<core::BlockPos> bedHead(const world::BlockStorage& blocks, core::BlockPos at);

    // Ставить обидві половини, at це ноги. false і жодних змін, якщо немає місця або підлоги
    bool placeBed(World& world, core::BlockPos at, const world::Block& bed, float yaw);

    // де встати біля ліжка; порожньо, якщо ліжка вже немає або все навколо забудоване
    std::optional<core::BlockPos> spotNearBed(const world::BlockStorage& blocks, core::BlockPos head);

    // чи є поруч із ліжком моб, який полює на гравців
    bool isMonsterNear(const World& world, core::BlockPos head);
}  // namespace gc::game