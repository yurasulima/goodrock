#pragma once

#include <optional>
#include <vector>

#include "core/Types.hpp"
#include "world/BlockStorage.hpp"

// Факел стоїть на підлозі або висить на стіні й падає разом з опорою
namespace gc::game {
    // На якій грані сусіда втримається факел у клітинці at. Спершу пробує ту, по якій клацнули,
    // далі стіни й підлогу, як ванільний клієнт; nullopt, якщо триматися немає за що
    std::optional<int> torchFace(const world::BlockStorage& blocks, core::BlockPos at, int clicked);

    // факели, які тримаються на цьому блоці
    std::vector<core::BlockPos> torchesOn(const world::BlockStorage& blocks, core::BlockPos support);
}  // namespace gc::game
