#include "Items.hpp"

#include <algorithm>

namespace gc::world {
    const Item* findItem(std::int16_t id) {
        const auto it = std::ranges::find(ITEMS, id, &Item::id);
        return it == ITEMS.end() ? nullptr : &*it;
    }
}