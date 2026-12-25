#pragma once

#include <cmath>
#include <cstdint>
#include <entt/entity/registry.hpp>
#include <unordered_map>
#include <vector>

#include "Components.hpp"

namespace gc::entity {
    class SpatialGrid {
    public:
        static constexpr float CELL = 16.f;

        // послідовна фаза, раз на тік
        void rebuild(const entt::registry& registry) {
            for (auto& [key, list] : cells_) {
                list.clear();  // пам'ять лишається для наступного тіка
            }
            for (auto [e, p, v] : registry.view<const Position, const Velocity>().each()) {
                cells_[key(cell(p.x), cell(p.z))].push_back(e);
            }
        }

        // викликає fn для всіх мобів із клітинок, які зачіпає коло
        template <class Fn>
        void query(float x, float z, float radius, Fn&& fn) const {
            for (int cx = cell(x - radius); cx <= cell(x + radius); ++cx) {
                for (int cz = cell(z - radius); cz <= cell(z + radius); ++cz) {
                    if (const auto it = cells_.find(key(cx, cz)); it != cells_.end()) {
                        for (const auto e : it->second) {
                            fn(e);
                        }
                    }
                }
            }
        }

    private:
        static int cell(float v) {
            return static_cast<int>(std::floor(v / CELL));
        }
        static std::uint64_t key(int x, int z) {
            return (static_cast<std::uint64_t>(static_cast<std::uint32_t>(x)) << 32) | static_cast<std::uint32_t>(z);
        }

        std::unordered_map<std::uint64_t, std::vector<entt::entity>> cells_;
    };
}  // namespace gc::entity
