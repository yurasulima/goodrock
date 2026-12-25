#pragma once

#include <cstdint>

#include "Types.hpp"

namespace gc::protocol {
    struct ItemStack {
        std::int16_t id = 0;  // 0: порожній слот
        std::int32_t stackId = 0;
        std::uint16_t count = 0;
        std::int32_t block = 0;  // хеш блока, який ставить предмет
    };

    // предмет без номера стака: у креативному меню й рецептах
    inline void writeItem(BinaryWriter& w, std::int16_t id, std::uint16_t count, std::int32_t block) {
        w.varint(id);
        w.le(count);
        w.varuint(0);  // metadata
        w.varint(block);
        if (id == 0) {
            w.varuint(0);  // даних предмета немає
            return;
        }
        w.varuint(10);           // далі 10 байтів даних предмета
        w.le(std::uint16_t{0});  // без NBT
        w.le(std::uint32_t{0});  // CanPlaceOn
        w.le(std::uint32_t{0});  // CanDestroy
    }

    inline void writeStack(BinaryWriter& w, const ItemStack& stack) {
        const bool empty = stack.id == 0;
        w.le(static_cast<std::uint16_t>(stack.id));
        w.le(stack.count);
        w.varuint(0);  // metadata
        w.boolean(!empty);
        if (!empty) {
            w.varint(stack.stackId);
        }
        w.varuint(static_cast<std::uint32_t>(stack.block));
        if (empty) {
            w.varuint(0);  // даних предмета немає
            return;
        }
        w.varuint(10);           // далі 10 байтів даних предмета
        w.le(std::uint16_t{0});  // без NBT
        w.le(std::uint32_t{0});  // CanPlaceOn
        w.le(std::uint32_t{0});  // CanDestroy
    }
}  // namespace gc::protocol
