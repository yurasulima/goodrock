#pragma once

#include <algorithm>

#include "world/item/ItemRegistry.hpp"

namespace gc::game {
    // Ситість гравця. Утома забирає спершу запас (клієнт його не показує), а потім саму шкалу
    struct Hunger {
        static constexpr int MAX = 20;  // десять ніжок, 1 це пів ніжки

        int food = MAX;
        float saturation = 5.f;  // запас від їжі
        float exhaustion = 0.f;  // утома: кожні 4 з'їдають одиницю запасу або шкали

        void tire(float points) {
            exhaustion += points;
            while (exhaustion >= 4.f) {
                exhaustion -= 4.f;
                if (saturation > 0.f) {
                    saturation = std::max(saturation - 1.f, 0.f);
                } else {
                    food = std::max(food - 1, 0);
                }
            }
        }

        void eat(const world::Food& meal) {
            food = std::min(food + meal.nutrition, MAX);
            // запас не буває більшим за саму шкалу
            const float extra = static_cast<float>(meal.nutrition) * meal.saturation * 2.f;
            saturation = std::min(saturation + extra, static_cast<float>(food));
        }

        bool isFull() const {
            return food == MAX;
        }
        bool canHeal() const {
            return food >= 18;
        }
        bool isStarving() const {
            return food == 0;
        }
    };
}  // namespace gc::game