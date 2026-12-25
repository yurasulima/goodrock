#pragma once

#include <cstdint>
#include <entt/entity/registry.hpp>
#include <initializer_list>
#include <span>
#include <string_view>
#include <unordered_map>

#include "BlockProperty.hpp"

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
        // новий вид без властивостей: add("minecraft:glass", Mineable{0.3f}, Loot{})
        template <class... Components>
        entt::entity add(std::string_view name, const Components&... components) {
            return create(name, {}, components...);
        }

        // Новий вид з усіма станами: add("minecraft:oak_log", {PILLAR_AXIS}, Mineable{2.f}).
        // Властивості мають іти за алфавітом; std::logic_error, якщо такий блок уже є
        template <class... Components>
        entt::entity add(std::string_view name, std::initializer_list<BlockProperty> properties,
                         const Components&... components) {
            return create(name, std::span{properties.begin(), properties.size()}, components...);
        }

        // nullptr, якщо такого блока немає в реєстрі
        const Block* find(std::int32_t hash) const;

        // перший стан виду з таким ім'ям: його ставить предмет; nullptr, якщо виду немає
        const Block* find(std::string_view name) const;

        // невідомий блок вважаємо твердим
        bool isSolid(std::int32_t hash) const;

        // компонент виду; nullptr, якщо його немає
        template <class Component>
        const Component* get(const Block& block) const {
            return types_.try_get<Component>(block.type);
        }

    private:
        template <class... Components>
        entt::entity create(std::string_view name, std::span<const BlockProperty> properties,
                            const Components&... components) {
            const auto type = types_.create();
            types_.emplace<BlockType>(type, name);
            (types_.emplace<Components>(type, components), ...);
            addStates(type, name, properties);
            return type;
        }

        // по стану на кожне поєднання значень
        void addStates(entt::entity type, std::string_view name, std::span<const BlockProperty> properties);

        entt::registry types_;  // сутність тут це вид блока, а не блок у світі
        std::unordered_map<std::int32_t, Block> states_;
        std::unordered_map<std::string_view, std::int32_t> firstStates_;
    };

    // усі блоки, які знає ядро
    BlockRegistry vanillaBlocks();
}  // namespace gc::world
