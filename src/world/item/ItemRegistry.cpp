#include "ItemRegistry.hpp"

#include <stdexcept>
#include <string>

namespace gc::world {
    void ItemRegistry::add(std::string_view name, std::int16_t id, Category category) {
        if (byId_.contains(id) || byName_.contains(name)) {
            throw std::logic_error("предмет уже є в реєстрі: " + std::string{name});
        }
        byId_.emplace(id, items_.size());
        byName_.emplace(name, items_.size());
        items_.push_back({.type = types_.create(), .name = name, .id = id, .category = category});
    }

    void ItemRegistry::tag(std::string_view tag, std::initializer_list<std::string_view> names) {
        for (const auto name : names) {
            tags_[tag].push_back(require(name).id);
        }
    }
    int ItemRegistry::burnTime(std::int16_t id) const {
        const auto* item = find(id);
        const auto* burns = item ? get<Burns>(*item) : nullptr;
        return burns ? burns->ticks : 0;
    }
    const std::vector<std::int16_t>& ItemRegistry::tagged(std::string_view tag) const {
        static const std::vector<std::int16_t> NONE;
        const auto it = tags_.find(tag);
        return it == tags_.end() ? NONE : it->second;
    }

    const Item* ItemRegistry::find(std::int16_t id) const {
        const auto it = byId_.find(id);
        return it == byId_.end() ? nullptr : &items_[it->second];
    }

    const Item* ItemRegistry::find(std::string_view name) const {
        const auto it = byName_.find(name);
        return it == byName_.end() ? nullptr : &items_[it->second];
    }

    int ItemRegistry::maxStack(std::int16_t id) const {
        const auto* item = find(id);
        const auto* stack = item ? get<MaxStack>(*item) : nullptr;
        return stack ? stack->count : DEFAULT_STACK;
    }

    std::int32_t ItemRegistry::blockOf(std::int16_t id) const {
        const auto* item = find(id);
        const auto* places = item ? get<PlacesBlock>(*item) : nullptr;
        return places ? places->block : 0;
    }

    const Tool* ItemRegistry::toolOf(std::int16_t id) const {
        const auto* item = find(id);
        return item ? get<Tool>(*item) : nullptr;
    }

    const Food* ItemRegistry::foodOf(std::int16_t id) const {
        const auto* item = find(id);
        return item ? get<Food>(*item) : nullptr;
    }

    int ItemRegistry::durabilityOf(std::int16_t id) const {
        const auto* item = find(id);
        const auto* durability = item ? get<Durability>(*item) : nullptr;
        return durability ? durability->max : 0;  // 0: не зношується
    }

    int ItemRegistry::attackDamage(std::int16_t id) const {
        const auto* item = find(id);
        if (!item) {
            return 1;
        }
        if (const auto* weapon = get<Weapon>(*item)) {
            return weapon->damage;
        }
        const auto* tool = get<Tool>(*item);
        if (!tool) {
            return 1;
        }
        const int base = static_cast<int>(tool->tier) + 1;  // дерево 2, камінь 3, залізо 4, алмаз 5
        switch (tool->kind) {
            case ToolKind::AXE:
                return base + 2;
            case ToolKind::PICKAXE:
            case ToolKind::HOE:
                return base + 1;
            default:
                return base;
        }
    }

    const Item& ItemRegistry::require(std::string_view name) const {
        const auto* item = find(name);
        if (!item) {
            throw std::logic_error("такого предмета немає: " + std::string{name});
        }
        return *item;
    }
}  // namespace gc::world
