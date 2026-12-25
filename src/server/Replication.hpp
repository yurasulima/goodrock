#pragma once

#include <entt/entity/registry.hpp>
#include "entity/SpatialGrid.hpp"
#include <cstdint>
#include <unordered_set>
#include "Session.hpp"
#include <unordered_map>
namespace gc::server {
    // known: id мобів, яких цей гравець уже бачить

    struct PlayerView {
        std::uint64_t id;
        std::string name;
        protocol::Vec3 position;  // ноги
        Look look;
    };

    inline protocol::Uuid uuidFor(std::uint64_t id) {
        protocol::Uuid uuid{};
        for (int i = 0; i < 8; ++i) {
            uuid[15 - i] = static_cast<std::uint8_t>(id >> (8 * i));
        }
        return uuid;
    }
    void replicate(const entt::registry& registry, const entity::SpatialGrid& grid, entity::Position center,
                   Session& session, std::unordered_map<std::uint64_t, std::uint64_t>& known, std::uint64_t tick);
    void replicatePlayers(const std::vector<PlayerView>& players, std::uint64_t self,
                          Session& session, std::unordered_set<std::uint64_t>& known);

}