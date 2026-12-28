#pragma once

#include <cstdint>
#include <vector>

#include "World.hpp"
#include "core/Types.hpp"
#include "world/item/Tool.hpp"

namespace gc::game {
    // клік по блоку: куди, чим і як
    struct BlockUse {
        core::BlockPos at;
        int face;                           // 0 низ, 1 верх, 2 північ, 3 південь, 4 захід, 5 схід
        bool upperHalf = false;             // клацнув у верхню половину грані
        std::int16_t item = 0;              // номер предмета в руці, 0: порожня рука
        const world::Tool* tool = nullptr;  // якщо цим предметом ще й працюють
        float yaw = 0.f;                    // куди дивиться гравець
        bool sneaking = false;
    };

    enum class UseResult {
        NOTHING,     // клік нічого не дав
        DONE,        // двері чи люк відчинено або зачинено
        WINDOW,      // треба показати гравцеві вікно цього блока
        TOOL_WORN,   // попрацював інструментом
        ITEM_SPENT,  // предмет став блоком
        REFUSED,     // хотів поставити блок, але тут не можна
    };

    struct UseOutcome {
        UseResult result;
        // лише для REFUSED: де клієнт міг уже намалювати блок, якого немає
        std::vector<core::BlockPos> restore{};
    };

    // Спершу взаємодія із самим блоком, далі робота інструментом, насіння,
    // і лише якщо нічого з цього не підійшло, предмет ставиться як блок
    UseOutcome useBlock(World& world, const BlockUse& use);
}  // namespace gc::game
