#include "Farming.hpp"

#include "world/block/Blocks.hpp"

namespace gc::game {
    namespace {
        constexpr int WATER_REACH = 4;  // на скільки блоків убік дістає вода
        constexpr int MAX_MOISTURE = 7;

        // вода на рівні грядки або на блок вище, у квадраті 9x9
        bool hasWater(const world::BlockStorage& blocks, core::BlockPos at) {
            const auto water = blocks.types().find(world::blocks::WATER.hash)->type;
            for (int y = at.y; y <= at.y + 1; ++y) {
                for (int x = at.x - WATER_REACH; x <= at.x + WATER_REACH; ++x) {
                    for (int z = at.z - WATER_REACH; z <= at.z + WATER_REACH; ++z) {
                        const auto* block = blocks.types().find(blocks.getBlock(x, y, z));
                        if (block && block->type == water) {
                            return true;
                        }
                    }
                }
            }
            return false;
        }
    }  // namespace

    void tickFarmland(world::BlockStorage& blocks, core::BlockPos at) {
        const auto& types = blocks.types();
        const auto* block = types.find(blocks.getBlock(at.x, at.y, at.z));
        if (!block || !types.has<world::Farmland>(*block)) {
            return;
        }
        const int moisture = block->index;  // властивість одна, тож номер стану це і є вологість
        if (hasWater(blocks, at)) {
            if (moisture < MAX_MOISTURE) {
                blocks.setBlock(at.x, at.y, at.z, types.with(*block, {{.key = "moisturized_amount", .value = MAX_MOISTURE}}));
            }
        } else if (moisture > 0) {
            blocks.setBlock(at.x, at.y, at.z, types.with(*block, {{.key = "moisturized_amount", .value = moisture - 1}}));
        } else {
            blocks.setBlock(at.x, at.y, at.z, world::blocks::DIRT.hash);
        }
    }
}  // namespace gc::game