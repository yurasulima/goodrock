#pragma once

#include <cmath>
#include <cstdint>
#include <optional>

#include "world/block/Blocks.hpp"

namespace gc::game {
    // блок, який гравець зараз копає
    struct Digging {
        int x, y, z;
        int face;               // з якого боку, для частинок
        std::int32_t block;     // що там стояло на початку
        std::uint64_t started;  // тік сервера
        int ticks;              // скільки треба копати
    };

    // скільки тіків копати блок рукою; nullopt, якщо зламати не можна
    inline std::optional<int> digTicks(const world::Block& block) {
        if (block.hardness < 0.f) {
            return std::nullopt;
        }
        const float ticks = block.hardness * (block.byHand ? 30.f : 100.f);
        return static_cast<int>(std::ceil(ticks - 0.001f));  // 0.3f * 30 це трохи більше за 9
    }
}  // namespace gc::game
