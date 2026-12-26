#pragma once

#include <cstdint>
#include <variant>
#include <vector>

#include "item/ItemStack.hpp"

namespace gc::world {
    // предмети, що лежать у блоці: скриня
    struct Container {
        std::vector<ItemStack> slots;

        // де друга половина великої скрині: крок 1 або -1 по одній з осей; обидва 0, якщо скриня звичайна
        std::int8_t pairX = 0;
        std::int8_t pairZ = 0;

        bool isPaired() const {
            return pairX != 0 || pairZ != 0;
        }
    };

    // Дані одного блока, яким замало хеша стану.
    // Нові види дописувати лише в кінець: місце в списку записується на диск
    using BlockEntity = std::variant<Container>;

    struct PlacedBlockEntity {
        std::uint32_t cell;  // місце в чанку, Chunk::cellAt
        BlockEntity entity;
    };
}  // namespace gc::world
