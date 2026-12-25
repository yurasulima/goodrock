#pragma once

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

#include "entity/Components.hpp"
#include "world/BlockStorage.hpp"

namespace gc::game {
    // пам'ятає найвищу точку падіння й рахує шкоду, коли гравець торкнувся землі
    class FallTracker {
    public:
        // викликати для кожної позиції від клієнта; повертає шкоду, 1 це пів серця
        int update(float y, bool standing, bool inWater) {
            peak_ = std::max(peak_, y);
            if (!standing && !inWater) {
                return 0;  // ще летить
            }
            const float height = std::exchange(peak_, y) - y;
            if (inWater || height <= SAFE_HEIGHT) {
                return 0;
            }
            return static_cast<int>(std::floor(height - SAFE_HEIGHT));  // неповний блок не рахуємо
        }

    private:
        static constexpr float SAFE_HEIGHT = 2.95f;  // три блоки мінус дрібка на похибку float

        float peak_ = std::numeric_limits<float>::lowest();
    };

    // чи є під ногами твердий блок
    bool isStanding(const world::BlockStorage& blocks, const entity::Position& feet);
    bool isInWater(const world::BlockStorage& blocks, const entity::Position& feet);
}  // namespace gc::game
