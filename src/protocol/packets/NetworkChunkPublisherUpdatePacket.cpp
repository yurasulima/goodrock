#include "NetworkChunkPublisherUpdatePacket.hpp"

namespace gc::protocol {

    void NetworkChunkPublisherUpdatePacket::write(BinaryWriter& writer) const {
        writer.blockPos(x_, y_, z_);
        writer.varuint(blockRadius_);
        writer.le(std::uint32_t{0});  // збережені чанки
    }

}  // namespace gc::protocol
