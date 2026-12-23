#include "JigsawStructureDataPacket.hpp"

namespace gc::protocol {

    void JigsawStructureDataPacket::write(BinaryWriter& writer) const {
        writer.u8(10);  // NBT: кореневий compound з порожнім ім'ям
        writer.string("");
        for (const auto* name : {"processors", "template_pools", "jigsaws", "structure_sets"}) {
            writer.u8(9);  // список
            writer.string(name);
            writer.u8(10);  // з compound-ів
            writer.varint(0);
        }
        writer.u8(0);
    }

}  // namespace gc::protocol
