#pragma once

#include "core/Types.hpp"
#include "world/BlockStorage.hpp"

namespace gc::game {
    // Паркан чіпляється до парканів, хвірток і рівних стін повних блоків. З'єднання рахує сервер, клієнт лише малює.
    // Викликати після кожної зміни блока at: оновлює його самого й чотирьох сусідів
    void updateFences(world::BlockStorage& blocks, core::BlockPos at);

    // стулка хвіртки тягнеться із заходу на схід; якщо ні, то з півночі на південь
    bool gateAlongX(const world::BlockRegistry& types, const world::Block& gate);
}  // namespace gc::game