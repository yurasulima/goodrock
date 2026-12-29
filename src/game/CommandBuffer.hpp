#pragma once

#include <entt/entity/entity.hpp>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#include "entity/Components.hpp"
#include "entity/Mobs.hpp"

namespace gc::game {
    struct SpawnMob {
        entity::Position position;
        std::string_view type = entity::MOBS[0];  // лише назва з entity::MOBS
        bool walks = true;                        // false: стоїть на місці
    };

    struct SpawnItem {
        entity::Position position;
        entity::Velocity velocity;  // блоків за секунду
        entity::DroppedItem item;
    };

    struct Despawn {
        entt::entity target;
    };

    using Command = std::variant<SpawnMob, SpawnItem, Despawn>;

    class CommandBuffer {
    public:
        void push(Command command) {
            commands_.push_back(std::move(command));
        }

        // віддає все накопичене і лишає буфер порожнім
        std::vector<Command> take() {
            return std::exchange(commands_, {});
        }

    private:
        std::vector<Command> commands_;
    };
}  // namespace gc::game
