#pragma once

#include "Packet.hpp"
#include "protocol/ItemStack.hpp"

namespace gc::protocol {
    // предмет, що лежить на землі
    class AddItemActorPacket final : public OutboundPacket {
    public:
        AddItemActorPacket(std::uint64_t id, const ItemStack& stack, Vec3 position, Vec3 velocity)
            : entityId_{id}, stack_{stack}, position_{position}, velocity_{velocity} {}
        PacketId id() const override {
            return PacketId::ADD_ITEM_ACTOR;
        }

        void write(BinaryWriter& w) const override {
            w.varint(static_cast<std::int64_t>(entityId_));  // unique id
            w.varuint(entityId_);                            // runtime id
            writeStack(w, stack_);
            w.vec3(position_);
            w.vec3(velocity_);  // блоків за тік
            w.varuint(0);       // metadata
            w.boolean(false);   // не з вудки
        }

    private:
        std::uint64_t entityId_;
        ItemStack stack_;
        Vec3 position_;
        Vec3 velocity_;
    };
}  // namespace gc::protocol
