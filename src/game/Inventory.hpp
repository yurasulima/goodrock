#pragma once

#include <array>
#include <cstdint>
#include <utility>
#include <vector>

namespace gc::game {
    struct ItemStack {
        std::int16_t id = 0;  // номер предмета, 0: порожньо
        std::uint8_t count = 0;
        std::int32_t stackId = 0;  // унікальний номер стака, за ним клієнт звіряється
        std::uint16_t damage = 0;  // скільки разів ним уже скористалися
        bool empty() const {
            return count == 0;
        }
    };

    // Інвентар гравця. Методи повертають false і нічого не міняють, якщо дія неможлива.
    class Inventory {
    public:
        static constexpr int HOTBAR = 9;
        static constexpr int SLOTS = 36;    // 0..8 швидкі, 9..35 решта
        static constexpr int CURSOR = 36;   // те, що «в руці» мишки
        static constexpr int CREATED = 37;  // щойно взяте з креативного меню

        static constexpr int GRID = 38;  // сітка крафту: 4 клітинки інвентаря, за ними 9 верстака
        static constexpr int GRID_SLOTS = 13;
        const ItemStack& at(int slot) const {
            return stacks_.at(slot);
        }

        int add(std::int16_t id, int count, std::uint16_t damage = 0);
        void put(int slot, std::int16_t id, int count, std::uint16_t damage = 0);
        void wear(int slot);  // зношує на одиницю, останній раз ламає
        void clear(int slot) {
            stacks_.at(slot) = {};
        }
        bool move(int from, int to, int count);
        bool swap(int a, int b);
        bool remove(int from, int count);
        bool drop(int from, int count);  // викинути на землю
        void dropAll();                  // разом із курсором і сіткою крафту
        std::vector<ItemStack> takeDropped() {
            return std::exchange(dropped_, {});
        }

        // забирає в інвентар те, що лишилося на курсорі й у сітці крафту; false, якщо там порожньо
        bool returnItems();

    private:
        bool returnSlot(int slot);

        std::array<ItemStack, GRID + GRID_SLOTS> stacks_{};
        std::int32_t nextStackId_ = 1;
        std::vector<ItemStack> dropped_;  // викинуте за цей тік, забирає Server
    };
}  // namespace gc::game
