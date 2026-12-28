#include "NetworkSettingsPacket.hpp"

#include <cstdint>

#include "protocol/Constants.hpp"

namespace gc::protocol {

    void NetworkSettingsPacket::write(BinaryWriter& writer) const {
        writer.le(COMPRESSION_THRESHOLD);  // поріг стиснення
        writer.le(std::uint16_t{0});       // deflate
        writer.boolean(false);             // client throttle вимкнено
        writer.u8(0);                      // поріг throttle
        writer.f32(0);                     // throttle scalar
        writer.u8(0);                      // повтор втрачених даних у SCTP: звичайний
    }

}  // namespace gc::protocol
