#pragma once

#include <cstdint>
#include <optional>

#include "Packet.hpp"

namespace gc::protocol {
    // клієнт клацнув предметом по блоку
    struct BlockClick {
        int x, y, z;
        int face;  // 0 низ, 1 верх, 2 північ, 3 південь, 4 захід, 5 схід
        int slot;  // швидкий слот, 0..8
    };

    class InventoryTransactionPacket final : public InboundPacket {
    public:
        PacketId id() const override { return PacketId::INVENTORY_TRANSACTION; }

        void read(BinaryReader& r) override {
            r.varint();  // request id
            if (r.boolean()) {
                for (auto count = r.varuint(); count > 0; --count) {
                    r.u8();      // контейнер
                    r.string();  // номери слотів
                }
            }
            const auto type = r.varuint();
            const auto actions = r.varuint();
            for (auto left = actions; left > 0; --left) {
                skipAction(r);
            }
            dropped_ = type == NORMAL && actions > 0;
            if (type != USE_ITEM) {
                return;
            }
            const auto action = r.varint();
            r.u8();  // що спричинило
            BlockClick click{};
            click.x = static_cast<int>(r.varint());
            click.y = static_cast<int>(r.varint());
            click.z = static_cast<int>(r.varint());
            click.face = r.u8();
            click.slot = static_cast<int>(r.varint());
            // далі предмет і позиції від клієнта: не довіряємо, не читаємо
            if (action == CLICK_BLOCK) {
                click_ = click;
            }
        }

        const std::optional<BlockClick>& click() const { return click_; }
        // гравець викинув предмет клавішею
        bool dropped() const { return dropped_; }
    private:
        static constexpr std::uint64_t USE_ITEM = 2;
        static constexpr std::int64_t CLICK_BLOCK = 0;

        static void skipAction(BinaryReader& r) {
            r.varuint();  // джерело
            if (r.boolean()) {
                r.u8();  // вікно
            }
            if (r.boolean()) {
                r.varuint();  // прапорці
            }
            r.varuint();   // слот
            skipStack(r);  // було
            skipStack(r);  // стало
        }

        static void skipStack(BinaryReader& r) {
            r.le<std::uint16_t>();  // id
            r.le<std::uint16_t>();  // кількість
            r.varuint();            // metadata
            if (r.boolean()) {
                r.varint();  // номер стака
            }
            r.varuint();  // блок
            r.string();   // дані предмета
        }
        static constexpr std::uint64_t NORMAL = 0;
        bool dropped_ = false;
        std::optional<BlockClick> click_;
    };
}