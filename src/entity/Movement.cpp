#include "Movement.hpp"

#include <algorithm>
#include <cmath>
#include <tracy/Tracy.hpp>

#include "Components.hpp"
#include "world/block/Blocks.hpp"

namespace gc::entity {
    namespace {
        constexpr float GRAVITY = 32.f;   // блоків/с²
        constexpr float MAX_FALL = 18.f;  // менше блока за тік, щоб не пролетіти крізь підлогу

        int cell(float v) {
            return static_cast<int>(std::floor(v));
        }

        bool loaded(const world::BlockStorage& blocks, float x, float z) {
            return blocks.chunk(cell(x) >> 4, cell(z) >> 4) != nullptr;
        }

        // незавантажений чанк вважаємо стіною
        bool solid(const world::BlockStorage& blocks, float x, float y, float z) {
            return !loaded(blocks, x, z) || blocks.getBlock(cell(x), cell(y), cell(z)) != world::airBlock();
        }
    }

    void move(entt::registry& registry, const world::BlockStorage& blocks, float dt) {
        ZoneScoped;
        for (auto [entity, p, v] : registry.view<Position, Velocity>().each()) {
            if (!loaded(blocks, p.x, p.z)) {
                continue;  // чанка ще немає: моб чекає
            }
            v.y = std::max(v.y - GRAVITY * dt, -MAX_FALL);
            // далі все як було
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
                p.y = std::floor(y) + 1.f;  // стаємо на блок
                v.y = 0.f;
            } else {
                p.y = y;
            }
        }
    }
}
