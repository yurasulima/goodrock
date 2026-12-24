#include "ChunkEncoder.hpp"

#include <algorithm>
#include <stdexcept>

#include "core/BinaryStream.hpp"
#include "protocol/Constants.hpp"
#include "world/FlatGenerator.hpp"

namespace gc::server {
    const std::vector<std::uint8_t>& flatChunkPayload() {
        static const auto payload = encodeChunk(world::makeFlatChunk());
        return payload;
    }

    std::vector<std::uint8_t> encodeChunk(const world::Chunk& chunk) {
        constexpr int SIZE = world::Chunk::SIZE;
        constexpr int HEIGHT = world::Chunk::HEIGHT;
        core::BinaryWriter writer;
        for (int y = -protocol::EMPTY_SUB_CHUNKS_BELOW; y < 0; ++y) {  // порожні sub-chunk під нами
            writer.u8(9);
            writer.u8(0);
            writer.u8(static_cast<std::uint8_t>(y));
        }

        for (int section = 0; section < HEIGHT / SIZE; ++section) {
            std::vector<std::int32_t> palette;
            std::vector<std::uint8_t> indices;
            indices.reserve(SIZE * SIZE * SIZE);
            for (int x = 0; x < SIZE; ++x) {
                for (int z = 0; z < SIZE; ++z) {
                    for (int y = section * SIZE; y < (section + 1) * SIZE; ++y) {
                        const auto block = chunk.getBlock(x, y, z);
                        auto it = std::ranges::find(palette, block);
                        if (it == palette.end()) {
                            if (palette.size() == 256) {
                                throw std::length_error("забагато різних блоків");
                            }
                            it = palette.insert(palette.end(), block);
                        }
                        indices.push_back(static_cast<std::uint8_t>(it - palette.begin()));
                    }
                }
            }

            writer.u8(9);             // версія
            writer.u8(1);             // одне сховище
            writer.u8(static_cast<std::uint8_t>(section));
            writer.u8((8 << 1) | 1);  // 8 біт на блок
            writer.bytes(indices);
            writer.varint(static_cast<std::int64_t>(palette.size()));
            for (const auto block : palette) {
                writer.varint(block);
            }
        }

        writer.u8(1);      // біом: одне значення
        writer.varint(1);  // plains
        for (int i = 1; i < 24; ++i) {
            writer.u8(0xff);  // як попередній
        }
        writer.u8(0);  // border blocks
        return writer.data();
    }
}
