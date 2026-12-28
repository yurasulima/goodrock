#pragma once

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

#include "entity/Components.hpp"
#include "world/BlockStorage.hpp"

namespace gc::game {
    // пам'ятає найвищу точку падіння й каже, з якої висоти гравець упав
    class FallTracker {
    public:
        // викликати для кожної позиції від клієнта; повертає висоту падіння, 0 поки летить або впав у воду
        float update(float y, bool standing, bool inWater) {
            peak_ = std::max(peak_, y);
            if (!standing && !inWater) {
                return 0.f;  // ще летить
            }
            const float height = std::exchange(peak_, y) - y;
            return inWater ? 0.f : height;
        }

    private:
        float peak_ = std::numeric_limits<float>::lowest();
    };

    // шкода від падіння з такої висоти, 1 це пів серця
    inline int fallDamage(float height) {
        constexpr float SAFE_HEIGHT = 2.95f;  // три блоки мінус дрібка на похибку float
        // неповний блок не рахуємо
        return height <= SAFE_HEIGHT ? 0 : static_cast<int>(std::floor(height - SAFE_HEIGHT));
    }

    // чи є під ногами твердий блок
    bool isStanding(const world::BlockStorage& blocks, const entity::Position& feet);
    bool isInWater(const world::BlockStorage& blocks, const entity::Position& feet);
}  // namespace gc::game
