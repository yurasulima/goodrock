#pragma once

#include "core/Types.hpp"
#include "entity/Components.hpp"
#include "world/BlockStorage.hpp"
#include <random>
namespace gc::game {
    class World;

    // Випадковий тік грядки: біля води вона мокра, без води потроху сохне й стає землею
    void tickFarmland(world::BlockStorage& blocks, core::BlockPos at);
    // Випадковий тік рослини: інколи підростає; що краща грядка, то частіше
    void tickCrop(world::BlockStorage& blocks, core::BlockPos at, std::mt19937& random);

    // Гравець приземлився в точці feet, пролетівши height блоків. Грядка під ним може стати землею,
    // тоді рослина з неї випадає: стрибок топче у 3 випадках із 4, падіння з півтора блока завжди
    void trampleFarmland(World& world, const entity::Position& feet, float height);

    bool isCrop(const world::BlockStorage& blocks, int x, int y, int z);
    bool isRipe(const world::Block& crop);
}  // namespace gc::game