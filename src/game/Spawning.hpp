#pragma once

#include <cstdint>
#include <vector>

#include "core/Types.hpp"
#include "world/BlockStorage.hpp"

namespace gc::game {
    // чи вже досить темно, щоб монстри з'являлися просто неба
    bool isNight(std::int64_t time);

    // Підлоги в одному стовпці, на яких вистачає місця мобу заввишки два блоки, згори вниз.
    // Кожна точка це блок, у якому будуть ноги
    std::vector<core::BlockPos> standingSpots(const world::BlockStorage& blocks, int x, int z);

    // чи досить тут темно для монстра
    bool isDark(const world::BlockStorage& blocks, core::BlockPos at, bool night);
    // чи є під ногами трава й чи досить світла для тварини
    bool isLitGrass(const world::BlockStorage& blocks, core::BlockPos at, bool night);
}  // namespace gc::game
