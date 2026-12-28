#pragma once

#include "core/Types.hpp"
#include "world/BlockStorage.hpp"

namespace gc::game {
    // Випадковий тік грядки: біля води вона мокра, без води потроху сохне й стає землею
    void tickFarmland(world::BlockStorage& blocks, core::BlockPos at);
}  // namespace gc::game