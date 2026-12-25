#pragma once

#include <algorithm>
#include <cmath>

#include "entity/Components.hpp"

namespace gc::game {
    // запас відстані: щотіку поповнюється, рух його витрачає
    class MovementLimit {
    public:
        // викликати раз на тік; false, якщо гравець не міг так переміститися
        bool allow(const entity::Position& from, const entity::Position& to) {
            horizontal_ = std::min(horizontal_ + HORIZONTAL_PER_TICK, HORIZONTAL_MAX);
            vertical_ = std::min(vertical_ + VERTICAL_PER_TICK, VERTICAL_MAX);

            const float dx = to.x - from.x;
            const float dz = to.z - from.z;
            const float horizontal = std::sqrt(dx * dx + dz * dz);
            const float vertical = std::abs(to.y - from.y);
            if (horizontal > horizontal_ || vertical > vertical_) {
                return false;
            }
            horizontal_ -= horizontal;
            vertical_ -= vertical;
            return true;
        }

    private:
        static constexpr float HORIZONTAL_PER_TICK = 2.f;  // 40 блоків за секунду
        static constexpr float HORIZONTAL_MAX = 40.f;
        static constexpr float VERTICAL_PER_TICK = 4.f;    // падіння швидше за політ
        static constexpr float VERTICAL_MAX = 80.f;

        float horizontal_ = HORIZONTAL_MAX;
        float vertical_ = VERTICAL_MAX;
    };
}  // namespace gc::game