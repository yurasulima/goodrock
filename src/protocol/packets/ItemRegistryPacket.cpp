#include "ItemRegistryPacket.hpp"

namespace gc::protocol {

    void ItemRegistryPacket::write(BinaryWriter& writer) const {
        writer.varuint(items_.size());
        for (const auto& [name, id] : items_) {
            writer.string(name);
            writer.le(static_cast<std::uint16_t>(id));
            writer.boolean(false);  // не власний предмет сервера
            writer.varint(2);       // версія опису: звичайний ванільний
            writer.u8(10);          // порожній NBT compound
            writer.string("");
            writer.u8(0);
        }
    }

}  // namespace gc::protocol
