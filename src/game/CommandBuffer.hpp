#pragma once

#include <entt/entity/entity.hpp>
#include <utility>
#include <variant>
#include <vector>

#include "entity/Components.hpp"

namespace gc::game {
    struct SpawnMob {
        entity::Position position;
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
