#include "StackRequests.hpp"

#include <algorithm>
#include <cstdint>
#include <map>
#include <optional>

#include "world/item/Items.hpp"
#include "world/item/Recipes.hpp"

namespace gc::server {
    namespace {
        using game::Inventory;

        // слот у пакеті -> слот у нашому інвентарі
        std::optional<int> localSlot(const protocol::StackSlot& slot) {
            switch (slot.container) {
                case 12:  // швидкі слоти й інвентар разом
                case 28:  // швидкі слоти
                case 29:  // інвентар
                    return slot.slot < Inventory::SLOTS ? std::optional<int>{slot.slot} : std::nullopt;
                case 13:  // сітка крафту: 28..31
                    return slot.slot >= 28 && slot.slot < 28 + Inventory::GRID_SLOTS
                                   ? std::optional<int>{Inventory::GRID + slot.slot - 28}
                                   : std::nullopt;
                case 59:
                    return Inventory::CURSOR;
                case 60:
                    return Inventory::CREATED;
                default:
                    return std::nullopt;  // броня й скрині: ще немає
            }
        }

        // чи клієнт бачить у слоті те саме, що й ми
        bool sameStack(const Inventory& inventory, int slot, const protocol::StackSlot& seen) {
            return seen.stackId < 0 || seen.stackId == inventory.at(slot).stackId;
        }

        // Крафт у межах одного запиту: клієнт називає рецепт, витрачає складники й забирає результат.
        // Форму в сітці перевіряє клієнт, а ми стежимо, щоб витратили рівно те, що просить рецепт.
        class Craft {
        public:
            bool start(std::uint64_t recipeId, int times) {
                if (item_ != 0 || recipeId == 0 || recipeId > world::RECIPES.size() || times < 1) {
                    return false;
                }
                const auto& recipe = world::RECIPES[recipeId - 1];
                for (const auto id : recipe.input) {
                    if (id != 0) {
                        needed_[id] += times;
                    }
                }
                item_ = recipe.output;
                left_ = recipe.count * times;
                return true;
            }

            bool consume(Inventory& inventory, int slot, int count) {
                const auto it = needed_.find(inventory.at(slot).id);
                if (it == needed_.end() || count > it->second || !inventory.remove(slot, count)) {
                    return false;
                }
                it->second -= count;
                if (it->second == 0) {
                    needed_.erase(it);
                }
                refill(inventory);
                return true;
            }

            // з результату щойно забрали count штук
            void taken(Inventory& inventory, int count) {
                if (item_ != 0) {
                    left_ -= count;
                    refill(inventory);
                }
            }

            // усе витрачено й усе забрано; запит без крафту теж завершений
            bool finished() const {
                return needed_.empty() && left_ == 0;
            }

        private:
            // результат може бути більшим за стак, тому викладаємо його частинами
            void refill(Inventory& inventory) const {
                if (!needed_.empty()) {
                    return;
                }
                inventory.clear(Inventory::CREATED);
                if (left_ > 0) {
                    inventory.put(Inventory::CREATED, item_, std::min(left_, world::items().maxStack(item_)));
                }
            }

            std::int16_t item_ = 0;
            int left_ = 0;                        // скільки результату ще не забрали
            std::map<std::int16_t, int> needed_;  // чого й скільки ще треба витратити
        };

        bool applyAction(Inventory& inventory, Craft& craft, const protocol::StackAction& action) {
            using Type = protocol::StackAction::Type;
            if (action.type == Type::CRAFT) {
                return craft.start(action.recipeId, action.count);
            }
            if (action.type == Type::CREATE) {
                const auto& menu = world::items().all();
                if (action.creativeId == 0 || action.creativeId > menu.size()) {
                    return false;
                }
                const auto id = menu[action.creativeId - 1].id;
                inventory.put(Inventory::CREATED, id, world::items().maxStack(id));
                return true;
            }

            const auto from = localSlot(action.from);
            if (!from || !sameStack(inventory, *from, action.from)) {
                return false;
            }
            if (action.type == Type::CONSUME) {
                return craft.consume(inventory, *from, action.count);
            }
            if (action.type == Type::REMOVE) {
                return inventory.remove(*from, action.count);
            }
            if (action.type == Type::DROP) {
                return inventory.drop(*from, action.count);
            }
            const auto to = localSlot(action.to);
            if (!to || !sameStack(inventory, *to, action.to)) {
                return false;
            }
            return action.type == Type::SWAP ? inventory.swap(*from, *to) : inventory.move(*from, *to, action.count);
        }
    }  // namespace

    protocol::StackResponse applyRequest(Inventory& inventory, const protocol::StackRequest& request, bool creative) {
        protocol::StackResponse response{.id = request.id};
        if (!request.supported) {
            return response;
        }

        Inventory next = inventory;  // пробуємо на копії
        Craft craft;
        for (const auto& action : request.actions) {
            using Type = protocol::StackAction::Type;
            // брати з меню й знищувати можна лише в креативі
            const bool allowed = creative || (action.type != Type::CREATE && action.type != Type::REMOVE);
            const int created = next.at(Inventory::CREATED).count;
            if (!allowed || !applyAction(next, craft, action)) {
                return response;
            }
            if (const int left = next.at(Inventory::CREATED).count; left < created) {
                craft.taken(next, created - left);
            }
        }
        if (!craft.finished()) {
            return response;  // складники витратили б, а результат зник би
        }

        const auto report = [&](const protocol::StackSlot& slot) {
            if (const auto local = localSlot(slot)) {
                const auto& stack = next.at(*local);
                response.changed[slot.container][slot.slot] = {.count = stack.count, .stackId = stack.stackId, .damage = stack.damage};
            }
        };
        for (const auto& action : request.actions) {
            using Type = protocol::StackAction::Type;
            if (action.type != Type::CREATE && action.type != Type::CRAFT) {
                report(action.from);
            }
            if (action.type == Type::MOVE || action.type == Type::SWAP) {
                report(action.to);
            }
        }
        next.clear(Inventory::CREATED);
        inventory = next;
        response.ok = true;
        return response;
    }
}  // namespace gc::server
