#pragma once

#include <optional>

#include "core/Types.hpp"
#include "world/BlockStorage.hpp"

// Велика скриня це два звичайні блоки поруч, кожен зі своїми 27 слотами.
// Container кожної половини пам'ятає, з якого боку друга
namespace gc::game {
    using core::BlockPos;

    // блок із предметами очима гравця: скриня чи піч; у великої скрині спершу йдуть слоти лівої половини
    struct ContainerBlocks {
        BlockPos left;
        std::optional<BlockPos> right;  // є лише у великої скрині

        bool operator==(const ContainerBlocks&) const = default;
    };

    // порожньо, якщо в цьому блоці нічого не лежить; для обох половин великої відповідь однакова
    std::optional<ContainerBlocks> containerAt(const world::BlockStorage& blocks, BlockPos at);

    // щойно поставлена скриня зростається із сусідньою, якщо та дивиться туди ж і ще не має пари
    void joinChest(world::BlockStorage& blocks, BlockPos at);
    // ендер-скриня: предмети в ній свої в кожного гравця
    bool isEnderChest(const world::BlockStorage& blocks, BlockPos at);
    // цю половину зараз приберуть: друга стає звичайною скринею
    void splitChest(world::BlockStorage& blocks, BlockPos at);
}  // namespace gc::game
