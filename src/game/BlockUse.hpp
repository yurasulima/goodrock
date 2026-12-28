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
        std::uint16_t damage = 0;           // скільки разів ним уже скористалися
        std::int64_t map = 0;               // яка це мапа, 0: не мапа
        const world::Tool* tool = nullptr;  // якщо цим предметом ще й працюють
        float yaw = 0.f;                    // куди дивиться гравець
        bool sneaking = false;
        bool repeated = false;  // кнопку тримають: це повтор, а не новий клік
    };

    enum class UseResult {
        NOTHING,     // клік нічого не дав
        DONE,        // двері чи люк відчинено або зачинено
        WINDOW,      // треба показати гравцеві вікно цього блока
        TOOL_WORN,   // попрацював інструментом
        ITEM_SPENT,  // предмет став блоком
        ITEM_SWAPPED,  // предмет став іншим: порожнє відро повним або навпаки
        REFUSED,     // хотів поставити блок, але тут не можна
    };

    struct UseOutcome {
        UseResult result;
        // лише для REFUSED: де клієнт міг уже намалювати блок, якого немає
        std::vector<core::BlockPos> restore{};
        // лише для ITEM_SWAPPED: на що обміняти предмет
        std::int16_t newItem = 0;
    };

    // Спершу взаємодія із самим блоком, далі робота інструментом, насіння,
    // і лише якщо нічого з цього не підійшло, предмет ставиться як блок
    UseOutcome useBlock(World& world, const BlockUse& use);
}  // namespace gc::game
