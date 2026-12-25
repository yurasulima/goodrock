#pragma once

#include <cstdint>
#include <utility>
#include <vector>

#include "Packet.hpp"
#include "protocol/ItemStack.hpp"

namespace gc::protocol {
    // увесь інвентар гравця одразу
    class InventoryContentPacket final : public OutboundPacket {
    public:
        explicit InventoryContentPacket(std::vector<ItemStack> slots) : slots_{std::move(slots)} {}
        PacketId id() const override {
            return PacketId::INVENTORY_CONTENT;
        }

        void write(BinaryWriter& w) const override {
            w.varuint(0);  // вікно: інвентар гравця
            w.varuint(slots_.size());
            for (const auto& slot : slots_) {
                writeStack(w, slot);
            }
            w.u8(0);           // контейнер
            w.boolean(false);  // не динамічний
            writeStack(w, {});
        }

    private:
        std::vector<ItemStack> slots_;
    };
}  // namespace gc::protocol
