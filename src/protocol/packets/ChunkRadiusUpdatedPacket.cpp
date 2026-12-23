#include "ChunkRadiusUpdatedPacket.hpp"

namespace gc::protocol {

    void ChunkRadiusUpdatedPacket::write(BinaryWriter& writer) const {
        writer.varint(radius_);
    }

}  // namespace gc::protocol
