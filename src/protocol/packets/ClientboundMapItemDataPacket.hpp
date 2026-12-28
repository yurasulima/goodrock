#pragma once

#include <cstdint>
#include <span>

#include "Packet.hpp"

namespace gc::protocol {
    // Картинка мапи. Клієнт сам просить її пакетом MAP_INFO_REQUEST, коли бере в руки незнайому мапу
    class ClientboundMapItemDataPacket final : public OutboundPacket {
    public:
        static constexpr int SIZE = 128;

        // pixels: SIZE * SIZE точок, на кожну байти R, G, B, A
        ClientboundMapItemDataPacket(std::int64_t map, std::span<const std::uint8_t> pixels)
            : map_{map}, pixels_{pixels} {}

        PacketId id() const override {
            return PacketId::CLIENTBOUND_MAP_ITEM_DATA;
        }

        void write(BinaryWriter& w) const override {
            w.varint(map_);
            w.u8(0);          // вимір: звичайний світ
            w.boolean(true);  // замкнена: клієнт не домальовує місцевість сам
            w.blockPos(0, 0, 0);  // центр
            // далі необов'язкові поля: true, а за ним саме поле
            w.boolean(true);  // які мапи створюємо
            w.varuint(1);
            w.varint(map_);
            w.boolean(true);  // масштаб
            w.u8(0);
            w.boolean(false);                             // за ким стежити
            w.boolean(false);                             // позначки
            for (const int value : {SIZE, SIZE, 0, 0}) {  // ширина, висота, відступи зліва і згори
                w.boolean(true);
                w.varint(value);
            }
            w.boolean(true);
            w.varuint(SIZE * SIZE);
            w.bytes(pixels_);
        }

    private:
        std::int64_t map_;
        std::span<const std::uint8_t> pixels_;
    };
}  // namespace gc::protocol
