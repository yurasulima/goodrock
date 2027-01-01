#pragma once

#include <cstddef>
#include <cstdint>
#include <entt/entity/registry.hpp>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "Session.hpp"
#include "entity/SpatialGrid.hpp"
#include <optional>
namespace gc::server {
    // яким гравця бачать інші
    struct PlayerView {
        std::uint64_t id;
        std::string name;
        protocol::Vec3 position;  // ноги
        game::Look look;
        game::GameMode mode = game::GameMode::CREATIVE;
        bool visible = true;
        std::optional<core::BlockPos> bed = std::nullopt;  // якщо спить
    };

    // яку позначку гравця клієнт уже має на локатор-барі
    struct SentWaypoint {
        protocol::Vec3 position;
        std::size_t icon;
    };

    inline protocol::Uuid uuidFor(std::uint64_t id) {
        protocol::Uuid uuid{};
        for (int i = 0; i < 8; ++i) {
            uuid[15 - i] = static_cast<std::uint8_t>(id >> (8 * i));
        }
        return uuid;
    }

    // моби й предмети; known: id сутності, яку клієнт бачить -> тік, коли вона востаннє була поруч
    void replicate(const entt::registry& registry, const entity::SpatialGrid& grid, entity::Position center,
                   Session& session, std::unordered_map<std::uint64_t, std::uint64_t>& known, std::uint64_t tick);

    // інші гравці; known: id тих, кого клієнт уже бачить
    void replicatePlayers(const std::vector<PlayerView>& players, std::uint64_t self, Session& session,
                          std::unordered_set<std::uint64_t>& known);

    // id гравців, яких зараз видно; спільний для всіх, тож складаємо його раз на тік
    std::unordered_set<std::uint64_t> visibleIds(const std::vector<PlayerView>& players);

    // позначки гравців на локатор-барі, хоч би як далеко вони були;
    // visible: з visibleIds; sent: id гравця -> що клієнт уже має
    void replicateWaypoints(const std::vector<PlayerView>& players, const std::unordered_set<std::uint64_t>& visible,
                            std::uint64_t self, Session& session,
                            std::unordered_map<std::uint64_t, SentWaypoint>& sent);
}  // namespace gc::server
