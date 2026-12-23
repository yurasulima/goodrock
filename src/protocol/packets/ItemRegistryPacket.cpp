#include "ItemRegistryPacket.hpp"

namespace gc::protocol {

    void ItemRegistryPacket::write(BinaryWriter& writer) const {
        writer.varuint(0);  // реєстр поки порожній
    }

}  // namespace gc::protocol
