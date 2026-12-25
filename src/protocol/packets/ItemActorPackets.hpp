#pragma once

#include "Packet.hpp"

namespace gc::protocol {
    // предмет летить до того, хто його підібрав
    class TakeItemActorPacket final : public OutboundPacket {
    public:
        TakeItemActorPacket(std::uint64_t item, std::uint64_t taker) : item_{item}, taker_{taker} {}
        PacketId id() const override {
            return PacketId::TAKE_ITEM_ACTOR;
        }

        void write(BinaryWriter& w) const override {
            w.varuint(item_);
            w.varuint(taker_);
        }

    private:
        std::uint64_t item_;
        std::uint64_t taker_;
    };

    // у стаку на землі тепер інша кількість
    class ItemCountPacket final : public OutboundPacket {
    public:
        ItemCountPacket(std::uint64_t item, int count) : item_{item}, count_{count} {}
        PacketId id() const override {
            return PacketId::ACTOR_EVENT;
        }

        void write(BinaryWriter& w) const override {
            constexpr std::uint8_t UPDATE_STACK_SIZE = 69;
            w.varuint(item_);
            w.u8(UPDATE_STACK_SIZE);
            w.varint(count_);
            w.boolean(false);  // без окремої позиції
        }

    private:
        std::uint64_t item_;
        int count_;
    };
}  // namespace gc::protocol
