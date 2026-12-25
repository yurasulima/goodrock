#pragma once

#include <cstdint>

#include "Packet.hpp"
#include "protocol/ItemStack.hpp"

namespace gc::protocol {
    // один слот замість цілого вікна
    class InventorySlotPacket final : public OutboundPacket {
    public:
        static constexpr std::uint32_t UI = 124;  // курсор і сітка крафту

        InventorySlotPacket(std::uint32_t window, std::uint32_t slot, const ItemStack& stack)
            : window_{window}, slot_{slot}, stack_{stack} {}
        PacketId id() const override {
            return PacketId::INVENTORY_SLOT;
        }

        void write(BinaryWriter& w) const override {
            w.varuint(window_);
            w.varuint(slot_);
            w.boolean(false);  // без назви контейнера
            w.boolean(false);  // не всередині іншого предмета
            writeStack(w, stack_);
        }

    private:
        std::uint32_t window_;
        std::uint32_t slot_;
        ItemStack stack_;
    };
}  // namespace gc::protocol
