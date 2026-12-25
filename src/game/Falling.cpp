#include "Falling.hpp"

#include "world/block/Blocks.hpp"

namespace gc::game {
    namespace {
        int cell(float v) {
            return static_cast<int>(std::floor(v));
        }
    }  // namespace

    bool isStanding(const world::BlockStorage& blocks, const entity::Position& feet) {
        constexpr float GAP = 0.1f;  // дивимось трохи нижче ніг
        constexpr float HALF = 0.29f;  // справжні 0.3 зачепили б стіну, повз яку падаємо
        // перевіряємо чотири кути: на краю блока центр гравця вже над повітрям
        for (const float dx : {-HALF, HALF}) {
            for (const float dz : {-HALF, HALF}) {
                if (world::isSolid(blocks.getBlock(cell(feet.x + dx), cell(feet.y - GAP), cell(feet.z + dz)))) {
                    return true;
                }
            }
        }
        return false;
    }

    bool isInWater(const world::BlockStorage& blocks, const entity::Position& feet) {
        return blocks.getBlock(cell(feet.x), cell(feet.y), cell(feet.z)) == world::blocks::WATER.hash;
    }
}  // namespace gc::game
