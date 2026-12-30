#include "Movement.hpp"

#include <algorithm>
#include <cmath>
#include <tracy/Tracy.hpp>
#include "Bounds.hpp"
#include "Components.hpp"
#include "world/block/Blocks.hpp"

namespace gc::entity {
    namespace {
        constexpr float GRAVITY = 32.f;   // блоків/с²
        constexpr float MAX_FALL = 18.f;  // менше блока за тік, щоб не пролетіти крізь підлогу
        constexpr float ITEM_GRAVITY = 16.f;

        int cell(float v) {
            return static_cast<int>(std::floor(v));
        }

        bool loaded(const world::BlockStorage& blocks, float x, float z) {
            return blocks.chunk(cell(x) >> 4, cell(z) >> 4) != nullptr;
        }

        // незавантажений чанк вважаємо стіною
        bool solid(const world::BlockStorage& blocks, float x, float y, float z) {
            return !loaded(blocks, x, z) || blocks.isSolid(cell(x), cell(y), cell(z));
        }
    }  // namespace

    void move(entt::registry& registry, const world::BlockStorage& blocks, float dt) {
        ZoneScoped;
        for (auto [entity, p, v] : registry.view<Position, Velocity>(entt::exclude<DroppedItem>).each()) {
            if (!loaded(blocks, p.x, p.z)) {
                continue;  // чанка ще немає: моб чекає
            }
            v.y = std::max(v.y - GRAVITY * dt, -MAX_FALL);
            // стіна на рівні ніг або голови: розвертаємось
            const float x = p.x + v.x * dt;
            if (solid(blocks, x, p.y, p.z) || solid(blocks, x, p.y + 1.f, p.z)) {
                v.x = -v.x;
            } else {
                p.x = x;
            }
            const float z = p.z + v.z * dt;
            if (solid(blocks, p.x, p.y, z) || solid(blocks, p.x, p.y + 1.f, z)) {
                v.z = -v.z;
            } else {
                p.z = z;
            }

            const float y = p.y + v.y * dt;
            if (v.y < 0.f && solid(blocks, p.x, y, p.z)) {
                p.y = std::floor(y) + 1.f;
                v.y = 0.f;
            } else if (v.y > 0.f && solid(blocks, p.x, y + HEIGHT, p.z)) {
                v.y = 0.f;  // підкинуло ударом, а над головою стеля
            } else {
                p.y = y;
            }
        }
    }

    void moveItems(entt::registry& registry, const world::BlockStorage& blocks, float dt) {
        ZoneScoped;
        for (auto [entity, p, v, item] : registry.view<Position, Velocity, DroppedItem>().each()) {
            item.grown = false;
            item.moved = false;
            if (!loaded(blocks, p.x, p.z)) {
                continue;
            }
            if (solid(blocks, p.x, p.y, p.z)) {
                p.y = std::floor(p.y) + 1.f;  // засипало блоком: виштовхуємо нагору
                v = {};
                item.moved = true;
                continue;
            }
            const Position before = p;
            v.y = std::max(v.y - ITEM_GRAVITY * dt, -MAX_FALL);

            const float x = p.x + v.x * dt;
            if (solid(blocks, x, p.y, p.z)) {
                v.x = 0.f;
            } else {
                p.x = x;
            }
            const float z = p.z + v.z * dt;
            if (solid(blocks, p.x, p.y, z)) {
                v.z = 0.f;
            } else {
                p.z = z;
            }

            float slow = 0.98f;  // опір повітря
            const float y = p.y + v.y * dt;
            if (!solid(blocks, p.x, y, p.z)) {
                p.y = y;
            } else {
                if (v.y < 0.f) {
                    p.y = std::floor(y) + 1.f;  // лягаємо на блок
                    slow = 0.6f;                // і гальмуємо об нього
                }
                v.y = 0.f;
            }
            v.x = std::abs(v.x) < 0.05f ? 0.f : v.x * slow;
            v.z = std::abs(v.z) < 0.05f ? 0.f : v.z * slow;
            item.moved = p.x != before.x || p.y != before.y || p.z != before.z;
        }
    }
}  // namespace gc::entity
