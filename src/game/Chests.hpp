#pragma once

#include <optional>

#include "core/Types.hpp"
#include "world/BlockStorage.hpp"

// Велика скриня це два звичайні блоки поруч, кожен зі своїми 27 слотами.
// Container кожної половини пам'ятає, з якого боку друга
namespace gc::game {
    using core::BlockPos;

    // скриня очима гравця: у великої спершу йдуть слоти лівої половини
    struct Chest {
        BlockPos left;
        std::optional<BlockPos> right;  // порожньо у звичайної

        bool operator==(const Chest&) const = default;
    };

    // порожньо, якщо тут немає скрині; для обох половин великої відповідь однакова
    std::optional<Chest> chestAt(const world::BlockStorage& blocks, BlockPos at);

    // щойно поставлена скриня зростається із сусідньою, якщо та дивиться туди ж і ще не має пари
    void joinChest(world::BlockStorage& blocks, BlockPos at);

    // цю половину зараз приберуть: друга стає звичайною скринею
    void splitChest(world::BlockStorage& blocks, BlockPos at);
}  // namespace gc::game
