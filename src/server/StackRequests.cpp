#include "StackRequests.hpp"

#include <optional>

#include "world/item/Items.hpp"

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
                case 59:
                    return Inventory::CURSOR;
                case 60:
                    return Inventory::CREATED;
                default:
                    return std::nullopt;  // броня, крафт і скрині: ще немає
            }
        }

        // чи клієнт бачить у слоті те саме, що й ми
        bool sameStack(const Inventory& inventory, int slot, const protocol::StackSlot& seen) {
            return seen.stackId < 0 || seen.stackId == inventory.at(slot).stackId;
        }

        bool applyAction(Inventory& inventory, const protocol::StackAction& action) {
            using Type = protocol::StackAction::Type;
            if (action.type == Type::CREATE) {
                if (action.creativeId == 0 || action.creativeId > world::ITEMS.size()) {
                    return false;
                }
                inventory.put(Inventory::CREATED, world::ITEMS[action.creativeId - 1].id, Inventory::MAX_STACK);
                return true;
            }

            const auto from = localSlot(action.from);
            if (!from || !sameStack(inventory, *from, action.from)) {
                return false;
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
            return action.type == Type::SWAP ? inventory.swap(*from, *to)
                                             : inventory.move(*from, *to, action.count);
        }
    }

    protocol::StackResponse applyRequest(Inventory& inventory, const protocol::StackRequest& request, bool creative) {
        protocol::StackResponse response{.id = request.id};
        if (!request.supported) {
            return response;
        }

        Inventory next = inventory;  // пробуємо на копії
        for (const auto& action : request.actions) {
            using Type = protocol::StackAction::Type;
            // брати з меню й знищувати можна лише в креативі
            const bool allowed = creative || (action.type != Type::CREATE && action.type != Type::REMOVE);
            if (!allowed || !applyAction(next, action)) {
                return response;
            }
        }

        const auto report = [&](const protocol::StackSlot& slot) {
            if (const auto local = localSlot(slot)) {
                const auto& stack = next.at(*local);
                response.changed[slot.container][slot.slot] = {.count = stack.count, .stackId = stack.stackId};
            }
        };
        for (const auto& action : request.actions) {
            using Type = protocol::StackAction::Type;
            if (action.type != Type::CREATE) {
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
}