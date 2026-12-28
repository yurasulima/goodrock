#pragma once

#include <array>
#include <cstdint>
#include <utility>
#include <vector>

#include "world/item/ItemStack.hpp"

namespace gc::game {
    using world::ItemStack;

    // Інвентар гравця. Методи повертають false і нічого не міняють, якщо дія неможлива.
    class Inventory {
    public:
        static constexpr int HOTBAR = 9;
        static constexpr int SLOTS = 36;    // 0..8 швидкі, 9..35 решта
        static constexpr int CURSOR = 36;   // те, що «в руці» мишки
        static constexpr int CREATED = 37;  // щойно взяте з креативного меню

        static constexpr int GRID = 38;  // сітка крафту: 4 клітинки інвентаря, за ними 9 верстака
        static constexpr int GRID_SLOTS = 13;

        static constexpr int STORAGE = GRID + GRID_SLOTS;  // відкрита скриня чи піч, лише поки виконується запит
        static constexpr int STORAGE_SLOTS = 54;  // стільки у великої скрині

        const ItemStack& at(int slot) const {
            return stacks_.at(slot);
        }

        int add(std::int16_t id, int count, std::uint16_t damage = 0, std::int64_t map = 0);
        void put(int slot, std::int16_t id, int count, std::uint16_t damage = 0, std::int64_t map = 0);
        void set(int slot, const ItemStack& stack) {  // разом із номером стака
            stacks_.at(slot) = stack;
        }
        void wear(int slot);  // зношує на одиницю, останній раз ламає
        // один предмет зі слота стає іншим; якщо їх там кілька, новий іде у вільне місце, а як немає, то на землю
        void replaceOne(int slot, std::int16_t id, std::int64_t map = 0);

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

        std::array<ItemStack, STORAGE + STORAGE_SLOTS> stacks_{};
        std::vector<ItemStack> dropped_;  // викинуте за цей тік, забирає Server
    };
}  // namespace gc::game
