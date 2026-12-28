#pragma once

#include <optional>
#include <vector>

#include "BlockUse.hpp"
#include "World.hpp"
#include "core/Types.hpp"

// Рамка висить на стіні, показує один предмет, а коли її чіпають, пердить
namespace gc::game {
    // чи є за рамкою стіна; face: грань стіни, по якій клацнули
    bool canHang(const world::BlockStorage& blocks, core::BlockPos at, int face);

    // рамки, що висять на цьому блоці
    std::vector<core::BlockPos> framesOn(const world::BlockStorage& blocks, core::BlockPos wall);

    // клік: порожня бере предмет із руки, повна повертає свій; nullopt, якщо це не рамка
    std::optional<UseOutcome> useFrame(World& world, const BlockUse& use);

    // Удар вибиває предмет, а сама рамка лишається; drop: чи випаде він на землю.
    // false, якщо це не рамка або вона порожня
    bool emptyFrame(World& world, core::BlockPos at, bool drop);
}  // namespace gc::game
