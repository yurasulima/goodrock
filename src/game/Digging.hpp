#pragma once

#include <cmath>
#include <cstdint>

#include "world/item/Items.hpp"

namespace gc::game {
    // блок, який гравець зараз копає
    struct Digging {
        int x, y, z;
        int face;               // з якого боку, для частинок
        std::int32_t block;     // що там стояло на початку
        std::uint64_t started;  // тік сервера
        int ticks;              // скільки треба копати
    };

    // скільки тіків копати блок; tool == nullptr: рукою
    inline int digTicks(const world::Mineable& block, const world::Tool* tool) {
        const bool harvest = world::canHarvest(block, tool);
        const bool faster = harvest && tool && tool->kind == block.tool;
        const float ticks = block.hardness * (harvest ? 30.f : 100.f) / (faster ? tool->speed : 1.f);
        return static_cast<int>(std::ceil(ticks - 0.001f));  // 0.3f * 30 це трохи більше за 9
    }
}  // namespace gc::game
