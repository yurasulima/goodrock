#pragma once

#include "world/block/BlockRegistry.hpp"

// Ванільні блоки 1.26.60 за вкладками креативного меню
namespace gc::world {
    void addConstruction(BlockRegistry& registry);
    void addNature(BlockRegistry& registry);
    void addItems(BlockRegistry& registry);
    void addTechnical(BlockRegistry& registry);
}  // namespace gc::world
