#include "FlatGenerator.hpp"

#include <string_view>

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
    BinaryWriter w;
    for (int y = -4; y < 0; ++y) {
        w.u8(9);  // version
        w.u8(0);  // no block storages
        w.u8(static_cast<std::uint8_t>(y));
    }
    w.u8(9);
    w.u8(1);  // one storage
    w.u8(0);  // y index
    w.u8(1);  // 0 bits per block, runtime palette
    w.varint(blockHash("minecraft:stone"));

    w.u8(1);      // biomes, first section: single value
    w.varint(1);  // plains
    for (int i = 1; i < 24; ++i) w.u8(0xff);  // same as previous
    w.u8(0);  // border blocks
    return w.data();
}

}  // namespace gc::world
