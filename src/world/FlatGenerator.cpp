#include "FlatGenerator.hpp"

#include <string_view>

#include "Chunk.hpp"
#include "protocol/BinaryStream.hpp"

namespace gc::world {
using protocol::BinaryWriter;
namespace {

// FNV-1a від стану блока у little-endian NBT
std::int32_t blockHash(std::string_view name) {
    BinaryWriter w;
    auto key = [&w](std::uint8_t type, std::string_view s) {
        w.u8(type);
        w.le(static_cast<std::uint16_t>(s.size()));
        for (char c : s) w.u8(static_cast<std::uint8_t>(c));
    };
    key(10, "");  // root compound
    key(8, "name");
    w.le(static_cast<std::uint16_t>(name.size()));
    for (char c : name) w.u8(static_cast<std::uint8_t>(c));
    key(10, "states");
    w.u8(0);  // end states
    w.u8(0);  // end root

    std::uint32_t hash = 0x811c9dc5;
    for (auto byte : w.data()) hash = (hash ^ byte) * 0x01000193;
    return static_cast<std::int32_t>(hash);
}

}  // namespace

// Sub-chunk -4..-1 порожні, sub-chunk 0 (y 0..15) суцільний камінь
    std::vector<std::uint8_t> flatChunkPayload() {
    const auto stone = blockHash("minecraft:stone");
    const auto dirt = blockHash("minecraft:dirt");
    const auto grass = blockHash("minecraft:grass_block");

    Chunk chunk{stone};
    for (int x = 0; x < Chunk::SIZE; ++x) {
        for (int z = 0; z < Chunk::SIZE; ++z) {
            for (int y = 12; y < 15; ++y) {
                chunk.setBlock(x, y, z, dirt);
            }
            chunk.setBlock(x, 15, z, grass);
        }
    }
    return chunk.serialize();
}

}  // namespace gc::world
