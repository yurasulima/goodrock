#include "ItemRegistryPacket.hpp"

namespace gc::protocol {
    namespace {
        // типи тегів NBT
        constexpr std::uint8_t END = 0;
        constexpr std::uint8_t BYTE = 1;
        constexpr std::uint8_t STRING = 8;
        constexpr std::uint8_t LIST = 9;
        constexpr std::uint8_t COMPOUND = 10;
        constexpr std::uint8_t INT = 3;
        constexpr std::uint8_t FLOAT = 5;
        // кожен тег починається з типу й імені
        void tag(BinaryWriter& writer, std::uint8_t type, std::string_view name) {
            writer.u8(type);
            writer.string(name);
        }
    }  // namespace

    void ItemRegistryPacket::write(BinaryWriter& writer) const {
        writer.varuint(items_.size());
        for (const auto& [name, id, crop, nutrition, saturation] : items_) {
            writer.string(name);
            writer.le(static_cast<std::uint16_t>(id));
            writer.boolean(false);  // не власний предмет сервера
            const bool described = !crop.empty() || nutrition > 0;
            writer.varint(described ? 0 : 2);  // версія опису: 2 опису немає, 0 він нижче
            tag(writer, COMPOUND, "");
            if (!crop.empty()) {
                writeSeed(writer, crop);
            }
            if (nutrition > 0) {
                writeFood(writer, nutrition, saturation);
            }
            writer.u8(END);
        }
    }

    // каже клієнту: це насіння, його сіють згори на грядку
    void ItemRegistryPacket::writeSeed(BinaryWriter& writer, std::string_view crop) {
        tag(writer, COMPOUND, "components");
        tag(writer, COMPOUND, "minecraft:seed");
        tag(writer, STRING, "crop_result");
        writer.string(crop);
        tag(writer, LIST, "plant_at");
        writer.u8(STRING);  // список рядків, у ньому один
        writer.varint(1);
        writer.string("minecraft:farmland");
        tag(writer, BYTE, "plant_at_any_solid_surface");
        writer.u8(0);
        tag(writer, STRING, "plant_at_face");
        writer.string("up");
        writer.u8(END);  // minecraft:seed
        writer.u8(END);  // components
    }

    // каже клієнту: це їдять, ось наскільки воно ситне і скільки жувати
    void ItemRegistryPacket::writeFood(BinaryWriter& writer, int nutrition, float saturation) {
        tag(writer, COMPOUND, "components");
        tag(writer, COMPOUND, "minecraft:food");
        tag(writer, BYTE, "can_always_eat");
        writer.u8(0);
        tag(writer, INT, "cooldown_time");
        writer.varint(0);
        tag(writer, STRING, "cooldown_type");
        writer.string("");
        tag(writer, INT, "nutrition");
        writer.varint(nutrition);
        tag(writer, INT, "on_use_action");
        writer.varint(-1);
        tag(writer, LIST, "on_use_range");
        writer.u8(FLOAT);  // список із трьох дробових
        writer.varint(3);
        writer.f32(8.f);
        writer.f32(8.f);
        writer.f32(8.f);
        tag(writer, FLOAT, "saturation_modifier");
        writer.f32(saturation);
        tag(writer, STRING, "using_converts_to");
        writer.string("");
        writer.u8(END);  // minecraft:food
        tag(writer, INT, "minecraft:use_duration");
        writer.varint(32);  // тіків
        writer.u8(END);     // components
    }
}  // namespace gc::protocol