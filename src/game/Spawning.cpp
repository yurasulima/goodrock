#include "Spawning.hpp"

#include "WorldTime.hpp"
#include "world/Light.hpp"

namespace gc::game {
    bool isNight(std::int64_t time) {
        // саме між цими тіками небо дає не більше 7
        const auto hour = time % DAY_LENGTH;
        return hour >= 13'188 && hour <= 22'812;
    }

    std::vector<core::BlockPos> standingSpots(const world::BlockStorage& blocks, int x, int z) {
        using world::Chunk;
        std::vector<core::BlockPos> spots;
        const auto* chunk = blocks.chunk(x >> 4, z >> 4);
        if (!chunk) {
            return spots;
        }
        const auto& types = blocks.types();
        int free = 2;  // скільки вільних блоків поспіль над поточним; над світом місця вдосталь
        for (int i = Chunk::SUB_CHUNKS - 1; i >= 0; --i) {
            const auto& cube = chunk->subChunks()[static_cast<std::size_t>(i)];
            const auto look = [&](std::int32_t hash, int y) {
                const auto* block = types.find(hash);
                if (block && block->opaque && free >= 2 && hash != world::blocks::BEDROCK.hash) {
                    spots.push_back({.x = x, .y = y + 1, .z = z});
                }
                free = block && !block->solid && !types.has<world::Liquid>(*block) ? free + 1 : 0;
            };
            const int bottom = Chunk::MIN_Y + i * Chunk::SIZE;
            if (cube.bits() == 0) {
                // куб з одного блока: вистачить глянути на два верхні
                look(cube.palette().front(), bottom + 15);
                look(cube.palette().front(), bottom + 14);
                continue;
            }
            for (int y = Chunk::SIZE - 1; y >= 0; --y) {
                look(cube.get(x & 15, y, z & 15), bottom + y);
            }
        }
        return spots;
    }

    bool isDark(const world::BlockStorage& blocks, core::BlockPos at, bool night) {
        return (night || world::skyLight(blocks, at) <= 7) && world::blockLight(blocks, at) == 0;
    }

    bool isLitGrass(const world::BlockStorage& blocks, core::BlockPos at, bool night) {
        constexpr int BRIGHT = 7;
        if (blocks.getBlock(at.x, at.y - 1, at.z) != world::blocks::GRASS.hash) {
            return false;
        }
        return (!night && world::skyLight(blocks, at) >= BRIGHT) || world::blockLight(blocks, at) >= BRIGHT;
    }
}  // namespace gc::game
