#pragma once
#include "world/item/Tool.hpp"
#include <cstddef>
#include <cstdint>
#include <entt/entity/registry.hpp>
#include <string_view>
#include <unordered_map>
#include <vector>
#include <initializer_list>
namespace gc::world {
    // вкладка креативного меню, числа з протоколу
    enum class Category : std::uint8_t { CONSTRUCTION = 1, NATURE = 2, EQUIPMENT = 3, ITEMS = 4 };

    // компонент: предмет можна поставити; без нього це просто предмет
    struct PlacesBlock {
        std::int32_t block;  // хеш стану
    };

    // компонент: відро; порожнє набирає рідину, повне її виливає
    struct Bucket {
        std::string_view liquid;  // який блок усередині; порожньо: відро порожнє
    };

    struct Food {
        int nutrition;     // скільки повертає шкалі голоду
        float saturation;  // наскільки ситна: більше число, довший запас
    };
    // компонент: насіння; на грядці з нього виростає цей блок
    struct Plants {
        std::string_view crop;
    };
    // компонент: скільки штук влазить в один слот; без нього DEFAULT_STACK
    struct MaxStack {
        int count;
    };
    // компонент: запальничка
    struct Ignites {};
    // компонент: паливо для печі
    struct Burns {
        int ticks;  // 200 тіків це один переплавлений предмет
    };
    // компонент: у креативному меню такого немає
    struct Hidden {};

    // вид предмета; усе інше про нього кажуть компоненти
    struct Item {
        entt::entity type;
        std::string_view name;
        std::int16_t id;  // номер у протоколі, з ванільного списку
        Category category;
    };

    // Заповнюється один раз, далі тільки читається
    class ItemRegistry {
    public:
        static constexpr int DEFAULT_STACK = 64;

        // add("minecraft:stick", 323, Category::ITEMS); std::logic_error, якщо ім'я чи номер уже є
        void add(std::string_view name, std::int16_t id, Category category);

        // те саме одразу з компонентами: add("minecraft:bow", 302, Category::EQUIPMENT, MaxStack{1})
        template <class... Components>
        void add(std::string_view name, std::int16_t id, Category category, const Components&... components) {
            add(name, id, category);
            set(name, components...);
        }

        // дає предмету компоненти: set("minecraft:cake", MaxStack{1}); std::logic_error, якщо предмета немає
        template <class... Components>
        void set(std::string_view name, const Components&... components) {
            const auto type = require(name).type;
            (types_.emplace_or_replace<Components>(type, components), ...);
        }
        // група предметів для рецептів; повторний виклик дописує до тієї самої групи
        void tag(std::string_view tag, std::initializer_list<std::string_view> names);

        // номери предметів із групи; порожньо, якщо такої групи немає
        const std::vector<std::int16_t>& tagged(std::string_view tag) const;
        // nullptr, якщо такого предмета немає
        const Item* find(std::int16_t id) const;
        const Item* find(std::string_view name) const;

        // усі предмети в порядку креативного меню
        const std::vector<Item>& all() const {
            return items_;
        }

        // компонент; nullptr, якщо його немає
        template <class Component>
        const Component* get(const Item& item) const {
            return types_.try_get<Component>(item.type);
        }

        // чи є в предмета компонент; для порожніх, як Hidden, бо get від них не працює
        template <class Component>
        bool has(const Item& item) const {
            return types_.all_of<Component>(item.type);
        }

        // те, що питають найчастіше; незнайомий предмет звичайний
        int maxStack(std::int16_t id) const;
        std::int32_t blockOf(std::int16_t id) const;  // 0, якщо це не блок
        const Tool* toolOf(std::int16_t id) const;  // nullptr, якщо це не інструмент
        const Food* foodOf(std::int16_t id) const;  // nullptr, якщо це не їдять
        int durabilityOf(std::int16_t id) const;
        int attackDamage(std::int16_t id) const;  // 1 це пів серця; рука чи звичайний предмет теж дають 1
        int burnTime(std::int16_t id) const;  // у тіках; 0, якщо не горить
    private:
        const Item& require(std::string_view name) const;

        entt::registry types_;  // сутність тут це вид предмета, а не предмет в інвентарі
        std::vector<Item> items_;
        std::unordered_map<std::int16_t, std::size_t> byId_;  // місце в items_
        std::unordered_map<std::string_view, std::size_t> byName_;
        std::unordered_map<std::string_view, std::vector<std::int16_t>> tags_;
    };

    ItemRegistry vanillaItems();
}  // namespace gc::world
