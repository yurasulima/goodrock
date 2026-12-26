#pragma once

#include <cstdint>
#include <utility>
#include <vector>

#include "Packet.hpp"
#include "protocol/ItemStack.hpp"

namespace gc::protocol {
    // усі слоти вікна одразу; вікно 0: інвентар гравця
    class InventoryContentPacket final : public OutboundPacket {
    public:
        explicit InventoryContentPacket(std::vector<ItemStack> slots, std::uint32_t window = 0)
            : slots_{std::move(slots)}, window_{window} {
        }

        PacketId id() const override {
            return PacketId::INVENTORY_CONTENT;
        }

        void write(BinaryWriter &w) const override {
            w.varuint(window_);
            w.varuint(slots_.size());
            for (const auto &slot: slots_) {
                writeStack(w, slot);
            }
            w.u8(0); // контейнер
            w.boolean(false); // не динамічний
            writeStack(w, {});
        }

    private:
        std::vector<ItemStack> slots_;
        std::uint32_t window_;
    };
} // namespace gc::protocol
