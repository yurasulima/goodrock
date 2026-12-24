#pragma once

#include <cstdint>
#include <utility>
#include <vector>

#include "Packet.hpp"

namespace gc::protocol {
    struct ItemStack {
        std::int16_t id = 0;  // 0: порожній слот
        std::uint16_t count = 0;
        std::int32_t block = 0;  // хеш блока, який ставить предмет
    };

    // увесь інвентар гравця одразу
    class InventoryContentPacket final : public OutboundPacket {
    public:
        explicit InventoryContentPacket(std::vector<ItemStack> slots) : slots_{std::move(slots)} {}
        PacketId id() const override { return PacketId::INVENTORY_CONTENT; }

        void write(BinaryWriter& w) const override {
            w.varuint(0);  // вікно: інвентар гравця
            w.varuint(slots_.size());
            std::int64_t stackId = 1;
            for (const auto& slot : slots_) {
                writeStack(w, slot, stackId++);
            }
            w.u8(0);               // контейнер
            w.boolean(false);      // не динамічний
            writeStack(w, {}, 0);  // предмет-сховище: немає
        }

    private:
        static void writeStack(BinaryWriter& w, const ItemStack& stack, std::int64_t stackId) {
            const bool empty = stack.id == 0;
            w.le(static_cast<std::uint16_t>(stack.id));
            w.le(stack.count);
            w.varuint(0);  // metadata
            w.boolean(!empty);
            if (!empty) {
                w.varint(stackId);  // унікальний номер стака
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

        std::vector<ItemStack> slots_;
    };
}