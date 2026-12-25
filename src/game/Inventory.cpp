#include "Inventory.hpp"

#include <utility>

namespace gc::game {
    void Inventory::put(int slot, std::int16_t id, int count) {
        stacks_.at(slot) = {.id = id, .count = static_cast<std::uint8_t>(count), .stackId = nextStackId_++};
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
                target.stackId = nextStackId_++;  // стак розділився, другій частині новий номер
            }
        } else if (target.id == source.id && target.count + count <= MAX_STACK) {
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

    bool Inventory::returnCursor() {
        if (at(CURSOR).empty()) {
            return false;
        }
        for (int slot = 0; slot < SLOTS; ++slot) {
            if (at(slot).empty()) {
                return move(CURSOR, slot, at(CURSOR).count);
            }
        }
        clear(CURSOR);  // місця немає, а в креативі предмета не шкода
        return true;
    }
}