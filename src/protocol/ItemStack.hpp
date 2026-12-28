#pragma once

#include <cstdint>
#include <string_view>

#include "Types.hpp"

namespace gc::protocol {
    struct ItemStack {
        std::int16_t id = 0;  // 0: порожній слот
        std::int32_t stackId = 0;
        std::uint16_t count = 0;
        std::int32_t block = 0;  // хеш блока, який ставить предмет
        std::uint16_t damage = 0;
        std::int64_t map = 0;  // 0: не мапа
    };

    // дані предмета (NBT): зношеність і номер мапи
    inline void writeItemData(BinaryWriter& w, std::uint16_t damage, std::int64_t map) {
        // типи тегів
        constexpr std::uint8_t INT = 3;
        constexpr std::uint8_t LONG = 4;
        constexpr std::uint8_t COMPOUND = 10;

        if (damage == 0 && map == 0) {
            w.varuint(10);           // далі 10 байтів
            w.le(std::uint16_t{0});  // без NBT
        } else {
            BinaryWriter tags;  // окремо, бо спершу треба записати довжину
            const auto tag = [&tags](std::uint8_t type, std::string_view name) {
                tags.u8(type);
                tags.le(static_cast<std::uint16_t>(name.size()));
                for (const char c : name) {
                    tags.u8(static_cast<std::uint8_t>(c));
                }
            };
            if (damage != 0) {
                tag(INT, "Damage");
                tags.i32(damage);
            }
            if (map != 0) {
                tag(LONG, "map_uuid");
                tags.le(static_cast<std::uint64_t>(map));
            }
            w.varuint(tags.data().size() + 15);  // решта полів займає 15 байтів
            w.le(std::uint16_t{0xffff});         // є NBT
            w.u8(1);                             // версія
            w.u8(COMPOUND);                      // без імені
            w.le(std::uint16_t{0});
            w.bytes(tags.data());
            w.u8(0);  // кінець compound
        }
        w.le(std::uint32_t{0});  // CanPlaceOn
        w.le(std::uint32_t{0});  // CanDestroy
    }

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

        writeItemData(w, stack.damage, stack.map);
    }
}  // namespace gc::protocol
