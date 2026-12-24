#include "FlatGenerator.hpp"

#include <string_view>

#include "Chunk.hpp"
#include "../core/BinaryStream.hpp"

#include "protocol/Constants.hpp"
namespace gc::world {
    using core::BinaryWriter;
    namespace {

        // FNV-1a від стану блока у little-endian NBT
        std::int32_t blockHash(std::string_view name) {
            BinaryWriter w;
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

    }  // namespace

    std::int32_t airBlock() {
        static const auto air = blockHash("minecraft:air");
        return air;
    }
    Chunk generateChunk(int /*cx*/, int /*cz*/) {
        return makeFlatChunk();
    }
    Chunk makeFlatChunk() {
        Chunk chunk{airBlock()};
        const auto stone = blockHash("minecraft:stone");
        const auto dirt = blockHash("minecraft:dirt");
        const auto grass = blockHash("minecraft:grass_block");
        for (int x = 0; x < Chunk::SIZE; ++x) {
            for (int z = 0; z < Chunk::SIZE; ++z) {
                for (int y = 0; y < 12; ++y) {
                    chunk.setBlock(x, y, z, stone);
                }
                for (int y = 12; y < 15; ++y) {
                    chunk.setBlock(x, y, z, dirt);
                }
                chunk.setBlock(x, 15, z, grass);
            }
        }
        return chunk;
    }

    const std::vector<std::uint8_t>& flatChunkPayload() {
        static const auto payload = makeFlatChunk().serialize();
        return payload;
    }


}  // namespace gc::world
