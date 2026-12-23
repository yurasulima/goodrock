#include "PlayStatusPacket.hpp"

#include <utility>

namespace gc::protocol {

    void PlayStatusPacket::write(BinaryWriter& writer) const {
        writer.i32_be(std::to_underlying(status_));  // саме big-endian
    }

}  // namespace gc::protocol