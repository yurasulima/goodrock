#include "LevelChunkPacket.hpp"

#include "protocol/Constants.hpp"

namespace gc::protocol {

    void LevelChunkPacket::write(BinaryWriter& writer) const {
        writer.varint(chunkX_);
        writer.varint(chunkZ_);
        writer.varint(0);                 // вимір
        writer.varuint(SENT_SUB_CHUNKS);  // кількість sub-chunk
        writer.boolean(false);            // без ліміту sub-chunk
        writer.boolean(false);            // без blob cache
        writer.varuint(0);                // blob hashes
        writer.varuint(payload_.size());
        writer.bytes(payload_);
        writer.boolean(false);  // оновлення біомів клієнтом
    }

}  // namespace gc::protocol
