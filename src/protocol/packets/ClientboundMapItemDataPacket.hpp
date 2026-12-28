#pragma once

#include <cstdint>
#include <span>

#include "Packet.hpp"

namespace gc::protocol {
    // Картинка мапи. Клієнт сам просить її пакетом MAP_INFO_REQUEST, коли бере в руки незнайому мапу
    class ClientboundMapItemDataPacket final : public OutboundPacket {
    public:
        static constexpr int SIZE = 128;

        // прямокутник на мапі, у точках
        struct Area {
            int x = 0, y = 0;
            int width = SIZE, height = SIZE;
        };

        // pixels: width * height точок, на кожну байти R, G, B, A. Без area це вся мапа
        ClientboundMapItemDataPacket(std::int64_t map, std::span<const std::uint8_t> pixels)
            : ClientboundMapItemDataPacket{map, pixels, Area{}} {}
        ClientboundMapItemDataPacket(std::int64_t map, std::span<const std::uint8_t> pixels, Area area)
            : map_{map}, pixels_{pixels}, area_{area} {}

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
            for (const int value : {area_.width, area_.height, area_.x, area_.y}) {
                w.boolean(true);
                w.varint(value);
            }
            w.boolean(true);
            w.varuint(static_cast<std::uint64_t>(area_.width * area_.height));
            w.bytes(pixels_);
        }

    private:
        std::int64_t map_;
        std::span<const std::uint8_t> pixels_;
        Area area_;
    };
}  // namespace gc::protocol
