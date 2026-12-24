#include "Blocks.hpp"
#include "core/BinaryStream.hpp"



namespace gc::world {
    std::int32_t blockHash(std::string_view name) {
        core::BinaryWriter w;
        // рядок NBT: довжина u16, потім байти
        auto string = [&w](std::string_view s) {
            w.le(static_cast<std::uint16_t>(s.size()));
            for (char c : s) {
                w.u8(static_cast<std::uint8_t>(c));
            }
        };
        auto tag = [&](std::uint8_t type, std::string_view key) {
            w.u8(type);
            string(key);
        };
        tag(10, "");  // root compound
        tag(8, "name");
        string(name);
        tag(10, "states");
        w.u8(0);  // end states
        w.u8(0);  // end root

        std::uint32_t hash = 0x811c9dc5;
        for (auto byte : w.data()) {
            hash = (hash ^ byte) * 0x01000193;
        }
        return static_cast<std::int32_t>(hash);
    }

    std::int32_t airBlock() {
        static const auto air = blockHash("minecraft:air");
        return air;
    }
}