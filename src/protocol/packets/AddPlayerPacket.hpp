#pragma once

#include <string_view>

#include "Packet.hpp"

namespace gc::protocol {
    class AddPlayerPacket final : public OutboundPacket {
    public:
        AddPlayerPacket(std::uint64_t id, const Uuid& uuid, std::string_view name, Vec3 position)
            : entityId_{id}, uuid_{uuid}, name_{name}, position_{position} {}
        PacketId id() const override { return PacketId::ADD_PLAYER; }

        void write(BinaryWriter& w) const override {
            w.uuid(uuid_);            // той самий, що в PlayerList
            w.string(name_);
            w.varuint(entityId_);     // runtime id
            w.string("");             // platform chat id
            w.vec3(position_);        // позиція ніг
            w.vec3({});               // швидкість
            w.f32(0.f);               // pitch
            w.f32(0.f);               // yaw
            w.f32(0.f);               // head yaw

            // предмет у руці: порожньо
            w.le(std::uint16_t{0});   // id
            w.le(std::uint16_t{0});   // кількість
            w.varuint(0);             // metadata
            w.boolean(false);         // без stack id
            w.varuint(0);             // block runtime id
            w.varuint(0);             // дані предмета

            w.varint(1);              // game type: creative
            w.varuint(0);             // entity metadata
            w.varuint(0);             // int properties
            w.varuint(0);             // float properties

            // abilities
            w.le(entityId_);          // unique id, 8 байт
            w.u8(1);                  // права гравця: member
            w.u8(0);                  // права на команди
            w.varuint(1);             // один шар
            w.le(std::uint16_t{1});   // базовий шар
            w.le(std::uint32_t{0});   // які abilities задані
            w.le(std::uint32_t{0});   // їхні значення
            w.f32(0.05f);             // швидкість польоту
            w.f32(1.f);               // вертикальна
            w.f32(0.1f);              // ходьба

            w.varuint(0);             // links
            w.boolean(false);         // не сидить на блоці
            w.string("");             // device id
            w.i32(-1);                // платформа: Unknown (0 не є значенням enum)
        }

    private:
        std::uint64_t entityId_;
        Uuid uuid_;
        std::string_view name_;
        Vec3 position_;
    };
}  // namespace gc::protocol