#include "ResourcePackStackPacket.hpp"

#include <cstdint>

namespace gc::protocol {

    void ResourcePackStackPacket::write(BinaryWriter& writer) const {
        writer.boolean(false);        // паки не обов'язкові
        writer.varuint(0);            // паків немає
        writer.string("*");           // версія базової гри
        writer.le(std::uint32_t{0});  // експериментів немає
        writer.boolean(false);        // експерименти не вмикались
        writer.boolean(false);        // editor-паків немає
    }

}  // namespace gc::protocol
