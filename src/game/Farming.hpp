#pragma once

#include "core/Types.hpp"
#include "world/BlockStorage.hpp"
#include <random>
namespace gc::game {
    // Випадковий тік грядки: біля води вона мокра, без води потроху сохне й стає землею
    void tickFarmland(world::BlockStorage& blocks, core::BlockPos at);
    // Випадковий тік рослини: інколи підростає; що краща грядка, то частіше
    void tickCrop(world::BlockStorage& blocks, core::BlockPos at, std::mt19937& random);

    bool isCrop(const world::BlockStorage& blocks, int x, int y, int z);
    bool isRipe(const world::Block& crop);
}  // namespace gc::game