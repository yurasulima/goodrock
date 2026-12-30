#pragma once

#include <cstdint>
#include <optional>

#include "Packet.hpp"

namespace gc::protocol {
    // клієнт клацнув предметом по блоку
    struct BlockClick {
        int x, y, z;
        int face;                // 0 низ, 1 верх, 2 північ, 3 південь, 4 захід, 5 схід
        int slot;                // швидкий слот, 0..8
        bool upperHalf = false;  // влучив у верхню половину блока
        bool repeated = false;   // кнопку тримають, клієнт сам повторює клік
    };

    // гравець викинув предмет клавішею
    struct ItemThrow {
        int slot;
        int count;
    };

    class InventoryTransactionPacket final : public InboundPacket {
    public:
        PacketId id() const override {
            return PacketId::INVENTORY_TRANSACTION;
        }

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
            ItemThrow thrown{};
            for (auto left = actions; left > 0; --left) {
                readAction(r, thrown);
            }
            if (type == NORMAL && thrown.count > 0) {
                thrown_ = thrown;
            }
            releasedItem_ = type == RELEASE_ITEM;


            if (type == USE_ITEM_ON_ACTOR) {
                const auto actor = r.varuint();
                if (r.varint() == ATTACK) {
                    attacked_ = actor;
                }
                return;
            }

            if (type != USE_ITEM) {
                return;
            }
            const auto action = r.varint();
            BlockClick click{};
            click.repeated = r.u8() == HELD_BUTTON;
            click.x = static_cast<int>(r.varint());
            click.y = static_cast<int>(r.varint());
            click.z = static_cast<int>(r.varint());
            click.face = r.u8();
            click.slot = static_cast<int>(r.varint());
            r.u8();                               // рука
            readCount(r);                         // предмет від клієнта: не довіряємо, дивимось у свій інвентар
            r.vec3();                             // де гравець: теж знаємо самі
            click.upperHalf = r.vec3().y > 0.5f;  // куди влучив, від кута блока
            if (action == CLICK_BLOCK) {
                click_ = click;
            }
            usedItem_ = action == CLICK_AIR;
            repeated_ = click.repeated;
        }

        // той самий клік усередині PlayerAuthInput: нам він не потрібен, але його треба пройти
        static void skipItemUse(BinaryReader& r) {
            r.varint();  // request id
            if (r.boolean()) {
                for (auto count = r.varuint(); count > 0; --count) {
                    r.u8();
                    r.string();
                }
            }
            ItemThrow ignored{};
            for (auto count = r.varuint(); count > 0; --count) {
                readAction(r, ignored);
            }
            r.varint();  // дія
            r.u8();      // що спричинило
            r.varint();  // x
            r.varint();  // y
            r.varint();  // z
            r.u8();      // грань
            r.varint();  // швидкий слот
            r.u8();      // рука
            readCount(r);
            r.vec3();     // де гравець
            r.vec3();     // куди влучив
            r.varuint();  // блок
            r.u8();
            r.u8();
        }

        const std::optional<BlockClick>& click() const {
            return click_;
        }
        const std::optional<ItemThrow>& thrown() const {
            return thrown_;
        }

        // кого вдарив: runtime id
        const std::optional<std::uint64_t>& attacked() const {
            return attacked_;
        }

        // почав користуватися предметом у руці або щойно доїв
        bool usedItem() const {
            return usedItem_;
        }
        // кнопку не щойно натиснули, а тримають
        bool repeated() const {
            return repeated_;
        }
        // відпустив кнопку, не доївши
        bool releasedItem() const {
            return releasedItem_;
        }
        static int readCount(BinaryReader& r) {
            r.le<std::uint16_t>();  // id
            const int count = r.le<std::uint16_t>();
            r.varuint();  // metadata
            if (r.boolean()) {
                r.varint();  // номер стака
            }
            r.varuint();  // блок
            r.string();   // дані предмета
            return count;
        }
        static void readAction(BinaryReader& r, ItemThrow& thrown) {
            const auto source = r.varuint();
            if (r.boolean()) {
                r.u8();  // вікно
            }
            if (r.boolean()) {
                r.varuint();  // прапорці
            }
            const auto slot = static_cast<int>(r.varuint());
            readCount(r);                    // було
            const int count = readCount(r);  // стало
            if (source == WORLD) {
                thrown.count = count;
            } else if (source == CONTAINER) {
                thrown.slot = slot;
            }
        }

    private:
        // що спричинило клік: 1 натиснув кнопку, 2 тримає її
        static constexpr std::uint8_t HELD_BUTTON = 2;
        // тип пакета
        static constexpr std::uint64_t NORMAL = 0;
        static constexpr std::uint64_t USE_ITEM = 2;
        static constexpr std::uint64_t USE_ITEM_ON_ACTOR = 3;
        // дія з істотою: 0 клацнув правою, 1 вдарив
        static constexpr std::int64_t ATTACK = 1;
        // дія предметом
        static constexpr std::int64_t CLICK_BLOCK = 0;
        // звідки зміна
        static constexpr std::uint64_t CONTAINER = 0;
        static constexpr std::uint64_t WORLD = 2;
        static constexpr std::uint64_t RELEASE_ITEM = 4;
        static constexpr std::int64_t CLICK_AIR = 1;
        bool usedItem_ = false;
        bool repeated_ = false;
        bool releasedItem_ = false;
        // викидання це дві дії: у слоті стало менше, а у світі з'явився предмет

        // з усього стака нам потрібна лише кількість


        std::optional<BlockClick> click_;
        std::optional<ItemThrow> thrown_;
        std::optional<std::uint64_t> attacked_;
    };
}  // namespace gc::protocol
