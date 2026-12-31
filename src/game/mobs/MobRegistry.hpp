#pragma once

#include <entt/entity/registry.hpp>
#include <functional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>

#include "entity/Components.hpp"

namespace gc::game {
    // Які моби є і з чого вони складені. Заповнюється один раз, далі тільки читається
    class MobRegistry {
    public:
        // add("minecraft:cow", Health{10}, Walks{1.5f}); std::logic_error, якщо такий моб уже є
        template <class... Components>
  void add(std::string_view name, const Components&... components) {
            const auto give = [=](entt::registry& registry, entt::entity e) {
                (registry.emplace<Components>(e, components), ...);
            };
            if (!kinds_.try_emplace(name, give).second) {
                throw std::logic_error{"моб уже є: " + std::string{name}};
            }
            build(name, samples_, samples_.create());
        }

        // та сама назва, але з реєстру, тож живе завжди; порожня, якщо такого моба немає
        std::string_view find(std::string_view name) const {
            const auto it = kinds_.find(name);
            return it == kinds_.end() ? std::string_view{} : it->first;
        }

        // дає сутності всі компоненти цього моба; std::out_of_range, якщо такого моба немає
        void build(std::string_view name, entt::registry& registry, entt::entity e) const {
            kinds_.at(name)(registry, e);
            registry.emplace<entity::Mob>(e, name);
        }
        const entt::registry& samples() const {
            return samples_;
        }
    private:
        using Build = std::function<void(entt::registry&, entt::entity)>;
        // по одному зразку кожного моба: так видно, хто що вміє


        std::unordered_map<std::string_view, Build> kinds_;
        entt::registry samples_;
    };
}  // namespace gc::game