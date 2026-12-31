#include "AddActorPacket.hpp"

namespace gc::protocol {
    namespace {
        constexpr std::uint64_t WIDTH_KEY = 53;
        constexpr std::uint64_t HEIGHT_KEY = 54;

        void writeFloat(BinaryWriter& writer, std::uint64_t key, float value) {
            constexpr std::uint8_t FLOAT = 3;
            writer.varuint(key);
            writer.varuint(FLOAT);  // тип клієнт чекає двічі
            writer.u8(FLOAT);
            writer.f32(value);
        }
    }  // namespace
    void AddActorPacket::write(BinaryWriter& writer) const {
        writer.varint(static_cast<std::int64_t>(entityId_));  // unique id
        writer.varuint(entityId_);                            // runtime id
        writer.string(type_);
        writer.vec3(position_);
        writer.vec3({});        // швидкість
        writer.f32(0.f);        // pitch
        writer.f32(0.f);        // yaw
        writer.f32(0.f);        // head yaw
        writer.f32(0.f);        // body yaw
        writer.varuint(0);      // атрибути

        writer.varuint(2);      // metadata: розмір тіла, щоб клієнт знав, куди влучати
        writeFloat(writer, WIDTH_KEY, width_);
        writeFloat(writer, HEIGHT_KEY, height_);

        writer.varuint(0);      // int properties
        writer.varuint(0);      // float properties
        writer.varuint(0);      // links
        writer.boolean(false);  // не сидить на блоці (нове в 1.26.60)
    }

}  // namespace gc::protocol
