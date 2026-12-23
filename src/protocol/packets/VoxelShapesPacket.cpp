#include "VoxelShapesPacket.hpp"

namespace gc::protocol {

    void VoxelShapesPacket::write(BinaryWriter& writer) const {
        writer.varuint(0);  // форми
        writer.varuint(0);  // імена
        writer.le(std::uint16_t{0});
    }

}  // namespace gc::protocol
