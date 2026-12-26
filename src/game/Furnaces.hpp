#pragma once

#include <cstddef>
#include <vector>

#include "core/Types.hpp"
#include "world/BlockStorage.hpp"

namespace gc::game {
    // Печі, у яких щось відбувається. Холодні сюди не входять, тож нічого не коштують,
    // скільки б їх не було у світі
    class Furnaces {
    public:
        static constexpr int COOK_TIME = 200;  // тіків на один предмет: 10 секунд

        // у печі щось змінили: наступний тік перевірить, чи є їй що робити
        void wake(core::BlockPos at);

        void tick(world::BlockStorage& blocks);

        std::size_t awake() const {
            return awake_.size();
        }

    private:
        std::vector<core::BlockPos> awake_;
    };
}  // namespace gc::game