#include "Items.hpp"

#include <algorithm>

namespace gc::world {
    const Item* findItem(std::int16_t id) {
        const auto it = std::ranges::find(ITEMS, id, &Item::id);
        return it == ITEMS.end() ? nullptr : &*it;
    }

    const Item* dropOf(const BlockRegistry& blocks, const Block& block) {
        const auto* mineable = blocks.get<Mineable>(block);
        if (!mineable || !mineable->byHand) {
            return nullptr;
        }
        const auto* loot = blocks.get<Loot>(block);
        const auto name = loot ? loot->item : blocks.get<BlockType>(block)->name;
        const auto it = std::ranges::find(ITEMS, name, &Item::name);
        return it == ITEMS.end() ? nullptr : &*it;
    }
}  // namespace gc::world
