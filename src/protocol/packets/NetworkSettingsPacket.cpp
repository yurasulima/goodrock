#include "NetworkSettingsPacket.hpp"

#include <cstdint>

namespace gc::protocol {

    void NetworkSettingsPacket::write(BinaryWriter& writer) const {
        writer.le(std::uint16_t{256});  // поріг стиснення
        writer.le(std::uint16_t{0});    // deflate
        writer.boolean(false);          // client throttle вимкнено
        writer.u8(0);                   // поріг throttle
        writer.f32(0);                  // throttle scalar
    }

}  // namespace gc::protocol
