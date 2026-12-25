#include "Items.hpp"

#include <algorithm>

namespace gc::world {
    const Item* findItem(std::int16_t id) {
        const auto it = std::ranges::find(ITEMS, id, &Item::id);
        return it == ITEMS.end() ? nullptr : &*it;
    }

    const Item* dropOf(const Block& block) {
        // скло б'ється, а з решти мають падати предмети, яких ще немає: книжки, глина, сніжки
        static constexpr std::array NOTHING{blocks::GLASS.hash,       blocks::BOOKSHELF.hash, blocks::GLOWSTONE.hash,
                                            blocks::SEA_LANTERN.hash, blocks::CLAY.hash,      blocks::SNOW.hash};
        if (!block.byHand || std::ranges::contains(NOTHING, block.hash)) {
            return nullptr;
        }
        const auto hash = block.hash == blocks::GRASS.hash ? blocks::DIRT.hash : block.hash;
        const auto it = std::ranges::find(ITEMS, hash, [](const Item& item) { return item.block.hash; });
        return it == ITEMS.end() ? nullptr : &*it;
    }
}  // namespace gc::world
