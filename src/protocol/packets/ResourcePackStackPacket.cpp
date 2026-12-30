#include "ResourcePackStackPacket.hpp"

#include <cstdint>
#include "protocol/Constants.hpp"

namespace gc::protocol {

    void ResourcePackStackPacket::write(BinaryWriter& writer) const {
        writer.boolean(false);        // паки не обов'язкові
        writer.varuint(0);            // паків немає
        writer.string(GAME_VERSION);  // без справжньої версії клієнт не вмикає нові блоки
        writer.le(std::uint32_t{0});  // експериментів немає
        writer.boolean(false);        // експерименти не вмикались
        writer.u8(0);                 // editor-паків немає
    }

}  // namespace gc::protocol
