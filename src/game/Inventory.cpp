#include "Inventory.hpp"

#include <algorithm>
#include <utility>

#include "world/item/Items.hpp"

namespace gc::game {
    int Inventory::add(std::int16_t id, int count, std::uint16_t damage, std::int64_t map) {
        const int max = world::items().maxStack(id);
        // спершу доповнюємо початі стаки
        for (int slot = 0; slot < SLOTS && count > 0; ++slot) {
            auto& stack = stacks_.at(slot);
            if (stack.id == id && !stack.empty() && stack.count < max) {
                const int part = std::min(count, max - stack.count);
                stack.count = static_cast<std::uint8_t>(stack.count + part);
                count -= part;
            }
        }
        // решту кладемо в порожні слоти
        for (int slot = 0; slot < SLOTS && count > 0; ++slot) {
            if (at(slot).empty()) {
                const int part = std::min(count, max);
                put(slot, id, part, damage, map);
                count -= part;
            }
        }
        return count;
    }



    void Inventory::wear(int slot) {
        auto& stack = stacks_.at(slot);
        const int max = world::items().durabilityOf(stack.id);
        if (max == 0) {
            return;  // не інструмент
        }
        stack.damage += 1;
        if (stack.damage >= max) {
            stack = {};  // зламався
        }
    }
    void Inventory::replaceOne(int slot, std::int16_t id, std::int64_t map) {
        if (!remove(slot, 1)) {
            return;
        }
        if (at(slot).empty()) {
            put(slot, id, 1, 0, map);
        } else if (add(id, 1, 0, map) > 0) {
            dropped_.push_back({.id = id, .count = 1, .stackId = world::nextStackId(), .map = map});
        }
    }

    void Inventory::put(int slot, std::int16_t id, int count, std::uint16_t damage, std::int64_t map) {
        stacks_.at(slot) = {.id = id,
                            .count = static_cast<std::uint8_t>(count),
                            .stackId = world::nextStackId(),
                            .damage = damage,
                            .map = map};
    }

    bool Inventory::move(int from, int to, int count) {
        auto& source = stacks_.at(from);
        auto& target = stacks_.at(to);
        if (from == to || to == CREATED || count <= 0 || count > source.count) {
            return false;
        }
        if (target.empty()) {
            const bool whole = count == source.count;
            target = source;
            target.count = static_cast<std::uint8_t>(count);
            if (!whole) {
                target.stackId = world::nextStackId();  // стак розділився, другій частині новий номер
            }
        } else if (target.id == source.id && target.count + count <= world::items().maxStack(target.id)) {
            target.count = static_cast<std::uint8_t>(target.count + count);
        } else {
            return false;
        }
        return remove(from, count);
    }

    bool Inventory::swap(int a, int b) {
        if (a == CREATED || b == CREATED) {
            return false;
        }
        std::swap(stacks_.at(a), stacks_.at(b));
        return true;
    }

    bool Inventory::remove(int from, int count) {
        auto& stack = stacks_.at(from);
        if (count <= 0 || count > stack.count) {
            return false;
        }
        stack.count = static_cast<std::uint8_t>(stack.count - count);
        if (stack.empty()) {
            stack = {};
        }
        return true;
    }

    bool Inventory::drop(int from, int count) {
        auto stack = at(from);  // копія, бо remove може очистити слот
        if (!remove(from, count)) {
            return false;
        }
        stack.count = static_cast<std::uint8_t>(count);
        dropped_.push_back(stack);
        return true;
    }

    void Inventory::dropAll() {
        clear(CREATED);
        for (int slot = 0; slot < GRID + GRID_SLOTS; ++slot) {
            drop(slot, at(slot).count);
        }
    }

    bool Inventory::returnItems() {
        bool returned = returnSlot(CURSOR);
        for (int slot = GRID; slot < GRID + GRID_SLOTS; ++slot) {
            returned |= returnSlot(slot);
        }
        return returned;
    }

    bool Inventory::returnSlot(int slot) {
        const auto stack = at(slot);  // копія: слот зараз очистимо
        if (stack.empty()) {
            return false;
        }
        const int left = add(stack.id, stack.count, stack.damage, stack.map);
        remove(slot, stack.count - left);
        drop(slot, left);  // що не влізло, падає на землю
        return true;
    }
}  // namespace gc::game
