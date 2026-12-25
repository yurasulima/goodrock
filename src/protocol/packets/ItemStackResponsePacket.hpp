#pragma once

#include <cstdint>
#include <map>
#include <utility>

#include "Packet.hpp"

namespace gc::protocol {
    struct ChangedSlot {
        std::uint8_t count = 0;
        std::int32_t stackId = 0;  // 0: порожньо
        std::uint16_t damage = 0;
    };

    struct StackResponse {
        std::int32_t id = 0;
        bool ok = false;
        // контейнер -> слот -> що там тепер
        std::map<std::uint8_t, std::map<std::uint8_t, ChangedSlot>> changed;
    };

    // «так» або «ні» на запит клієнта; після «ні» клієнт сам відкочує зміни
    class ItemStackResponsePacket final : public OutboundPacket {
    public:
        explicit ItemStackResponsePacket(StackResponse response) : response_{std::move(response)} {}
        PacketId id() const override {
            return PacketId::ITEM_STACK_RESPONSE;
        }

        void write(BinaryWriter& w) const override {
            w.varuint(1);  // одна відповідь
            w.u8(response_.ok ? 0 : 1);
            w.varint(response_.id);
            const bool any = response_.ok && !response_.changed.empty();
            w.boolean(any);
            if (!any) {
                return;
            }
            w.varuint(response_.changed.size());
            for (const auto& [container, slots] : response_.changed) {
                w.u8(container);
                w.boolean(false);  // не динамічний
                w.varuint(slots.size());
                for (const auto& [slot, now] : slots) {
                    w.u8(slot);
                    w.u8(slot);  // той самий слот удруге
                    w.u8(now.count);
                    w.boolean(now.stackId > 0);
                    if (now.stackId > 0) {
                        w.varint(now.stackId);
                    }
                    w.string("");      // власна назва
                    w.boolean(false);  // відфільтрована назва
                    w.varint(now.damage);
                }
            }
        }

    private:
        StackResponse response_;
    };
}  // namespace gc::protocol
