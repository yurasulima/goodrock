#include "Falling.hpp"

#include "entity/Bounds.hpp"
#include "world/block/Blocks.hpp"

namespace gc::game {
    namespace {
        int cell(float v) {
            return static_cast<int>(std::floor(v));
        }
    }  // namespace

    bool isStanding(const world::BlockStorage& blocks, const entity::Position& feet) {
        constexpr float GAP = 0.1f;  // дивимось трохи нижче ніг
        // перевіряємо чотири кути: на краю блока центр гравця вже над повітрям
        for (const float dx : {-entity::HALF_WIDTH, entity::HALF_WIDTH}) {
            for (const float dz : {-entity::HALF_WIDTH, entity::HALF_WIDTH}) {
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