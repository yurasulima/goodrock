#include "CreativeContentPacket.hpp"

namespace gc::protocol {

    void CreativeContentPacket::write(BinaryWriter& writer) const {
        writer.varuint(0);  // групи
        writer.varuint(0);  // предмети
    }

}  // namespace gc::protocol
