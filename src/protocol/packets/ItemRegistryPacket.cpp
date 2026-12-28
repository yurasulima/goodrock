#include "ItemRegistryPacket.hpp"

namespace gc::protocol {
    namespace {
        // типи тегів NBT
        constexpr std::uint8_t END = 0;
        constexpr std::uint8_t BYTE = 1;
        constexpr std::uint8_t STRING = 8;
        constexpr std::uint8_t LIST = 9;
        constexpr std::uint8_t COMPOUND = 10;

        // кожен тег починається з типу й імені
        void tag(BinaryWriter& writer, std::uint8_t type, std::string_view name) {
            writer.u8(type);
            writer.string(name);
        }
    }  // namespace

    void ItemRegistryPacket::write(BinaryWriter& writer) const {
        writer.varuint(items_.size());
        for (const auto& [name, id, crop] : items_) {
            writer.string(name);
            writer.le(static_cast<std::uint16_t>(id));
            writer.boolean(false);  // не власний предмет сервера
            writer.varint(crop.empty() ? 2 : 0);  // версія опису: 2 опису немає, 0 він нижче
            tag(writer, COMPOUND, "");
            if (!crop.empty()) {
                writeSeed(writer, crop);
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
}  // namespace gc::protocol