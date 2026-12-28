#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "core/Types.hpp"

namespace gc::game {
    class World;

    // Течія води. Рахує лише клітинки, біля яких щойно щось змінилося: океан, що стоїть, не коштує нічого
    class Water {
    public:
        static constexpr int DELAY = 5;                // тіків між кроками течії, як у ванілі
        static constexpr std::size_t PER_TICK = 1024;  // більше клітинок за тік не рахуємо, решта зачекає

        void tick(World& world);

        // скільки клітинок чекає на свій крок
        std::size_t awake() const;

    private:
        // Затримка в усіх однакова, тому досить кола з DELAY списків: будимо в той, що спливе останнім
        std::array<std::vector<core::BlockPos>, DELAY> queue_;
        std::size_t now_ = 0;
    };
}  // namespace gc::game