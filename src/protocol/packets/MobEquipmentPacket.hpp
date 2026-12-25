#pragma once

#include "InventoryTransactionPacket.hpp"
#include "Packet.hpp"

namespace gc::protocol {
    // гравець вибрав інший швидкий слот
    class MobEquipmentPacket final : public InboundPacket {
    public:
        PacketId id() const override {
            return PacketId::MOB_EQUIPMENT;
        }

        void read(BinaryReader& r) override {
            r.varuint();                               // runtime id: сам гравець
            InventoryTransactionPacket::readCount(r);  // предмету від клієнта не віримо
            slot_ = r.u8();
            r.u8();  // той самий слот ще раз
            window_ = r.u8();
        }

        int slot() const {
            return slot_;
        }
        // false: це про ліву руку
        bool isInventory() const {
            return window_ == 0;
        }

    private:
        int slot_ = 0;
        int window_ = 0;
    };
}  // namespace gc::protocol