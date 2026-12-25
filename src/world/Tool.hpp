#pragma once

#include <cstdint>

namespace gc::world {
    enum class ToolKind : std::uint8_t { NONE, PICKAXE, SHOVEL };

    // порядок важливий: кращий рівень більший
    enum class ToolTier : std::uint8_t { HAND, WOOD, STONE, IRON, DIAMOND };

    // компонент предмета: ним копають
    struct Tool {
        ToolKind kind;
        ToolTier tier;
        float speed;  // у скільки разів швидше за руку
    };
}  // namespace gc::world