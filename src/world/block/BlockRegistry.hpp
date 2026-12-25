#pragma once

#include <cstdint>
#include <entt/entity/registry.hpp>
#include <string_view>
#include <unordered_map>

#include "Blocks.hpp"

namespace gc::world {
    // вид блока: «дубова колода», спільне для всіх її поворотів
    struct BlockType {
        std::string_view name;
    };

    // компонент: блок можна викопати; без нього зламати не можна
    struct Mineable {
        float hardness;
        bool byHand = true;  // false: рукою довго, і нічого не випаде
    };

    // компонент: чи можна на блоці стояти; без нього блок твердий
    struct Collision {
        bool solid;
    };

    // компонент: що випадає замість самого блока; порожнє ім'я: нічого
    struct Loot {
        std::string_view item;
    };

    // один стан виду: «дубова колода, що лежить уздовж x»
    struct Block {
        entt::entity type;
        std::int32_t hash;
        bool solid;  // копія з Collision: фізика питає це щотіка
    };

    // Заповнюється до старту сервера, далі тільки читається
    class BlockRegistry {
    public:
        // новий вид з одним станом і компонентами: add(GLASS, Mineable{0.3f}, Loot{})
        template <class... Components>
        entt::entity add(const BlockId& id, const Components&... components) {
            const auto type = types_.create();
            types_.emplace<BlockType>(type, id.name);
            (types_.emplace<Components>(type, components), ...);
            addState(type, id.hash);
            return type;
        }

        // ще один стан того самого виду; std::logic_error, якщо такий хеш уже є
        void addState(entt::entity type, std::int32_t hash);

        // nullptr, якщо такого блока немає в реєстрі
        const Block* find(std::int32_t hash) const;

        // невідомий блок вважаємо твердим
        bool isSolid(std::int32_t hash) const;

        // компонент виду; nullptr, якщо його немає
        template <class Component>
        const Component* get(const Block& block) const {
            return types_.try_get<Component>(block.type);
        }

    private:
        entt::registry types_;  // сутність тут це вид блока, а не блок у світі
        std::unordered_map<std::int32_t, Block> states_;
    };

    // усі блоки, які знає ядро
    BlockRegistry vanillaBlocks();
}  // namespace gc::world
