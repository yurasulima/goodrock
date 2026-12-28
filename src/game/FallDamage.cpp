#include "FallDamage.hpp"

#include "world/block/Blocks.hpp"

namespace gc::game {
    namespace {
        int cell(float v) {
            return static_cast<int>(std::floor(v));
        }
    }  // namespace

    bool isStanding(const world::BlockStorage& blocks, const entity::Position& feet) {
        constexpr float GAP = 0.1f;    // дивимось трохи нижче ніг
        constexpr float HALF = 0.29f;  // справжні 0.3 зачепили б стіну, повз яку падаємо
        // перевіряємо чотири кути: на краю блока центр гравця вже над повітрям
        for (const float dx : {-HALF, HALF}) {
            for (const float dz : {-HALF, HALF}) {
                if (blocks.isSolid(cell(feet.x + dx), cell(feet.y - GAP), cell(feet.z + dz))) {
                    return true;
                }
            }
        }
        return false;
    }

    bool isInWater(const world::BlockStorage& blocks, const entity::Position& feet) {
        const auto& types = blocks.types();
        const auto* block = types.find(blocks.getBlock(cell(feet.x), cell(feet.y), cell(feet.z)));
        const bool flows = block && block->type == types.find(world::blocks::WATER.hash)->type;
        return flows || blocks.getLiquid(cell(feet.x), cell(feet.y), cell(feet.z)) != world::airBlock();
    }
}  // namespace gc::game
