#pragma once

#include <cstdint>
#include <atomic>

namespace gc::world {
    struct ItemStack {
        std::int16_t id = 0;  // номер предмета, 0: порожньо
        std::uint8_t count = 0;
        std::int32_t stackId = 0;  // унікальний номер стака, за ним клієнт звіряється
        std::uint16_t damage = 0;  // скільки разів ним уже скористалися
        std::int64_t map = 0;      // яка це мапа, 0: не мапа

        bool empty() const {
            return count == 0;
        }
        bool operator==(const ItemStack&) const = default;  // новий рядок

    };

    // Новий номер стака, лічильник один на всі інвентарі й скрині
    inline std::int32_t nextStackId() {
        static std::atomic<std::int32_t> next{1};
        return next.fetch_add(1, std::memory_order_relaxed);
    }
}  // namespace gc::world