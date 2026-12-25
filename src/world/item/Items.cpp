#include "Items.hpp"

#include <algorithm>
#include <iterator>
#include <unordered_map>

namespace gc::world {
    namespace {
        std::vector<Item> withBlocks() {
            const auto blocks = vanillaBlocks();
            std::vector<Item> items{std::begin(VANILLA_ITEMS), std::end(VANILLA_ITEMS)};
            for (auto& item : items) {
                const auto* block = blocks.find(item.name);
                if (item.block == 0 && block) {
                    item.block = block->hash;
                }
            }
            return items;
        }

        std::unordered_map<std::int16_t, const Item*> byId(const std::vector<Item>& items) {
            std::unordered_map<std::int16_t, const Item*> result;
            for (const auto& item : items) {
                result.emplace(item.id, &item);
            }
            return result;
        }
    }  // namespace

    const std::vector<Item> ITEMS = withBlocks();

    // після ITEMS: у межах файла змінні створюються по черзі
    static const auto ITEMS_BY_ID = byId(ITEMS);

    const Item* findItem(std::int16_t id) {
        const auto it = ITEMS_BY_ID.find(id);
        return it == ITEMS_BY_ID.end() ? nullptr : it->second;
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
