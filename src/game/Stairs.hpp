#pragma once

#include "core/Types.hpp"
#include "world/BlockStorage.hpp"

// Сходинки самі згинаються в кут, коли поруч стоять сходинки, повернуті боком.
// Форму кута клієнт не рахує, він малює ту, що записана в стані блока
namespace gc::game {
    // викликати, коли блок at з'явився або зник: перераховує кут у ньому та в чотирьох сусідів
    void updateStairs(world::BlockStorage& blocks, core::BlockPos at);
}  // namespace gc::game