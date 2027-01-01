#pragma once

#include "World.hpp"
#include "core/Types.hpp"

// Портал у Незер: рамка з обсидіану, заповнена блоками порталу. Переносити гравця він ще не вміє
namespace gc::game {
    // Якщо клітинка inside лежить у порожній рамці, заповнює рамку порталом. Кути рамки не обов'язкові
    bool lightPortal(World& world, core::BlockPos inside);

    // гасить портали, у яких щойно прибрали частину рамки або самого порталу
    void breakPortals(World& world, core::BlockPos removed);
}  // namespace gc::game
