#pragma once

#include <cstdint>

namespace gc::world {
    enum class ToolKind : std::uint8_t { NONE, PICKAXE, AXE, SHOVEL, HOE };

    // порядок важливий: кращий рівень більший
    enum class ToolTier : std::uint8_t { HAND, WOOD, STONE, IRON, DIAMOND };
    // компонент предмета: скільки разів ним можна скористатися
    struct Durability {
        int max;
    };

    // компонент предмета: скільки шкоди від удару, 1 це пів серця
    struct Weapon {
        int damage;
    };

    // компонент предмета: ним копають
    struct Tool {
        ToolKind kind;
        ToolTier tier;
        float speed;  // у скільки разів швидше за руку
    };
}  // namespace gc::world