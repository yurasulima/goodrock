#pragma once

#include <cstdint>
#include <optional>

#include "Digging.hpp"
#include "World.hpp"
#include "core/Types.hpp"
#include "world/item/ItemStack.hpp"
#include "world/item/Tool.hpp"

namespace gc::game {
    // Прибирає блок разом із другою половиною дверей і тим, що на ньому трималося.
    // Уміст скрині чи печі висипається; false, якщо тут немає світу
    bool removeBlock(World& world, core::BlockPos at);

    // предмет вискакує з блока
    void popItem(World& world, core::BlockPos at, const world::ItemStack& stack);

    // вода змила рослину: та випадає предметом, як і від удару рукою
    void washAway(World& world, core::BlockPos at);

    // висипає те, що випадає з блока block, який щойно стояв у at; tool == nullptr: рукою
    void dropLoot(World& world, core::BlockPos at, std::int32_t block, const world::Tool* tool = nullptr);

    // гравець почав копати на тіку now; порожньо, якщо цей блок не копається: повітря, вода, бедрок
    std::optional<Digging> startDigging(const world::BlockStorage& blocks, core::BlockPos at, int face,
                                        const world::Tool* tool, std::uint64_t now);

    // чи минуло досить часу і чи блок досі той самий
    bool isDug(const world::BlockStorage& blocks, const Digging& digging, std::uint64_t now);
}  // namespace gc::game
