#include "StackRequests.hpp"

#include <algorithm>
#include <cstdint>
#include <vector>
#include <optional>

#include "world/item/Items.hpp"
#include "world/item/Recipes.hpp"

namespace gc::server {
    namespace {
        using game::Inventory;

        // слот у пакеті -> слот у нашому інвентарі
        std::optional<int> localSlot(const protocol::StackSlot& slot) {
            if (isStorage(slot.container)) {
                return slot.slot < Inventory::STORAGE_SLOTS ? std::optional<int>{Inventory::STORAGE + slot.slot}
                                                            : std::nullopt;
            }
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
                    return std::nullopt;  // броня: ще немає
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
                const auto* recipe = world::recipes().find(recipeId);
                if (item_ != 0 || !recipe || recipe->station != world::Station::CRAFTING_TABLE || times < 1) {
                    return false;
                }
                for (const auto& ingredient : recipe->input) {
                    if (!ingredient.empty()) {
                        needed_.push_back({ingredient, times});
                    }
                }
                item_ = recipe->output;
                left_ = recipe->count * times;
                return true;
            }

            bool consume(Inventory& inventory, int slot, int count) {
                const auto item = inventory.at(slot).id;
                int rest = count;  // один стак може піти на кілька клітинок рецепта
                for (auto& need : needed_) {
                    if (need.ingredient.accepts(item)) {
                        const int used = std::min(rest, need.count);
                        need.count -= used;
                        rest -= used;
                    }
                }
                if (rest > 0 || !inventory.remove(slot, count)) {
                    return false;
                }
                std::erase_if(needed_, [](const Need& need) { return need.count == 0; });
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
            struct Need {
                world::Ingredient ingredient;
                int count;
            };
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
            std::vector<Need> needed_;  // чого й скільки ще треба витратити
        };

        bool applyAction(Inventory& inventory, Craft& craft, const protocol::StackAction& action) {
            using Type = protocol::StackAction::Type;
            if (action.type == Type::CRAFT) {
                return craft.start(action.recipeId, action.count);
            }
            if (action.type == Type::CREATE) {
                const auto& menu = world::creativeMenu();
                if (action.creativeId == 0 || action.creativeId > menu.size()) {
                    return false;
                }
                const auto id = menu[action.creativeId - 1]->id;
                inventory.put(Inventory::CREATED, id, world::items().maxStack(id));
                return true;
            }

            const auto from = localSlot(action.from);
            if (!from || !sameStack(inventory, *from, action.from)) {
                return false;
            }
            if (action.to.container == FURNACE_OUTPUT || (action.type == Type::SWAP && action.from.container == FURNACE_OUTPUT)) {
                return false;  // готове з печі лише забирають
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

    protocol::StackResponse applyRequest(Inventory& inventory, const protocol::StackRequest& request, bool creative,
                                         std::span<world::ItemStack* const> storage) {
        protocol::StackResponse response{.id = request.id};
        // слот блока, якого гравець не відкривав
        const auto missing = [&storage](const protocol::StackSlot& slot) {
            return isStorage(slot.container) && slot.slot >= storage.size();
        };
        if (!request.supported || std::ranges::any_of(request.actions, [&missing](const protocol::StackAction& action) {
                return missing(action.from) || missing(action.to);
            })) {
            return response;
            }

        Inventory next = inventory;  // пробуємо на копії
        for (std::size_t i = 0; i < storage.size(); ++i) {
            next.set(Inventory::STORAGE + static_cast<int>(i), *storage[i]);
        }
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
        for (std::size_t i = 0; i < storage.size(); ++i) {
            const int slot = Inventory::STORAGE + static_cast<int>(i);
            *storage[i] = next.at(slot);
            next.clear(slot);  // в інвентарі гравця чужі речі не лишаються
        }
        inventory = next;
        response.ok = true;
        return response;
    }
}  // namespace gc::server
