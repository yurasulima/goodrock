#include "Farming.hpp"

#include <algorithm>
#include <cmath>

#include "BlockBreak.hpp"
#include "World.hpp"
#include "world/block/Blocks.hpp"

namespace gc::game {
    namespace {
        constexpr int WATER_REACH = 4;  // на скільки блоків убік дістає вода
        constexpr int MAX_MOISTURE = 7;
        constexpr int MAX_GROWTH = 7;
        // вода на рівні грядки або на блок вище, у квадраті 9x9
        bool hasWater(const world::BlockStorage& blocks, core::BlockPos at) {
            for (int y = at.y; y <= at.y + 1; ++y) {
                for (int x = at.x - WATER_REACH; x <= at.x + WATER_REACH; ++x) {
                    for (int z = at.z - WATER_REACH; z <= at.z + WATER_REACH; ++z) {
                        const auto* block = blocks.types().find(blocks.getBlock(x, y, z));
                        if ((block && blocks.types().has<world::Liquid>(*block)) || blocks.getLiquid(x, y, z) != world::airBlock()) {
                            return true;
                        }
                    }
                }
            }
            return false;
        }

        // Наскільки добре рослині: від 0.5 до 10. Більше дають мокрі грядки під нею й довкола
        float growthSpeed(const world::BlockStorage& blocks, core::BlockPos at, entt::entity crop) {
            const auto& types = blocks.types();
            float speed = 1.f;
            for (int dx = -1; dx <= 1; ++dx) {
                for (int dz = -1; dz <= 1; ++dz) {
                    const auto* ground = types.find(blocks.getBlock(at.x + dx, at.y - 1, at.z + dz));
                    if (!ground || !types.has<world::Farmland>(*ground)) {
                        continue;
                    }
                    const float points = ground->index > 0 ? 3.f : 1.f;  // мокра чи суха
                    const bool under = dx == 0 && dz == 0;
                    speed += under ? points : points / 4.f;
                }
            }

            const auto same = [&](int dx, int dz) {
                const auto* block = types.find(blocks.getBlock(at.x + dx, at.y, at.z + dz));
                return block && block->type == crop;
            };
            const bool alongX = same(-1, 0) || same(1, 0);
            const bool alongZ = same(0, -1) || same(0, 1);
            const bool diagonal = same(-1, -1) || same(-1, 1) || same(1, -1) || same(1, 1);
            // рядками росте вдвічі швидше, ніж суцільним полем
            return (alongX && alongZ) || diagonal ? speed / 2.f : speed;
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
        } else if (!isCrop(blocks, at.x, at.y + 1, at.z)) {  // під рослиною суха грядка лишається грядкою
            blocks.setBlock(at.x, at.y, at.z, world::blocks::DIRT.hash);
        }
    }

    void tickCrop(world::BlockStorage& blocks, core::BlockPos at, std::mt19937& random) {
        const auto& types = blocks.types();
        const auto* block = types.find(blocks.getBlock(at.x, at.y, at.z));
        if (!block || !types.has<world::Crop>(*block) || isRipe(*block)) {
            return;
        }
        // на найкращій грядці це один шанс із трьох
        const int chances = static_cast<int>(25.f / growthSpeed(blocks, at, block->type));
        if (std::uniform_int_distribution{0, chances}(random) == 0) {
            blocks.setBlock(at.x, at.y, at.z, types.with(*block, {{.key = "growth", .value = block->index + 1}}));
        }
    }

    void trampleFarmland(World& world, const entity::Position& feet, float height) {
        constexpr float GAP = 0.1f;  // дивимось трохи нижче ніг: там сама грядка
        auto& blocks = world.blocks();
        const core::BlockPos at{static_cast<int>(std::floor(feet.x)), static_cast<int>(std::floor(feet.y - GAP)),
                                static_cast<int>(std::floor(feet.z))};
        const auto* block = blocks.types().find(blocks.getBlock(at.x, at.y, at.z));
        if (!block || !blocks.types().has<world::Farmland>(*block)) {
            return;
        }
        std::bernoulli_distribution tramples{std::clamp(height - 0.5f, 0.f, 1.f)};
        if (!tramples(world.random())) {
            return;
        }
        blocks.setBlock(at.x, at.y, at.z, world::blocks::DIRT.hash);
        if (isCrop(blocks, at.x, at.y + 1, at.z)) {
            washAway(world, {at.x, at.y + 1, at.z});
        }
    }

    bool isCrop(const world::BlockStorage& blocks, int x, int y, int z) {
        const auto* block = blocks.types().find(blocks.getBlock(x, y, z));
        return block && blocks.types().has<world::Crop>(*block);
    }

    bool isRipe(const world::Block& crop) {
        return crop.index == MAX_GROWTH;  // властивість одна, тож номер стану це і є ріст
    }
}  // namespace gc::game