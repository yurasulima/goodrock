#include "ResourcePacksInfoPacket.hpp"

namespace gc::protocol {

    void ResourcePacksInfoPacket::write(BinaryWriter& writer) const {
        for (int i = 0; i < 4; ++i) {
            writer.boolean(false);  // 4 прапорці
        }
        writer.uuid(Uuid{});        // template UUID
        writer.string("");          // версія template
        writer.varuint(0);          // паків немає
    }

}  // namespace gc::protocol