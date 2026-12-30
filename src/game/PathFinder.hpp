#pragma once

#include <vector>

#include "core/Types.hpp"
#include "world/BlockStorage.hpp"

namespace gc::game {
    // Чи може моб на зріст два блоки стояти ногами в цьому блоці
    bool canStand(const world::BlockStorage& blocks, core::BlockPos feet);

    // Шлях від from до to, крок за кроком, без самого from. Уміє обходити стіни, підійматися на блок
    // і спускатися на три. Якщо дійти не можна, веде туди, звідки до цілі найближче
    std::vector<core::BlockPos> findPath(const world::BlockStorage& blocks, core::BlockPos from, core::BlockPos to);
}  // namespace gc::game
