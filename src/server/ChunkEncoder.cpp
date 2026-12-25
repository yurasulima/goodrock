#include "ChunkEncoder.hpp"

#include "core/BinaryStream.hpp"
#include "world/FlatGenerator.hpp"

namespace gc::server {
    namespace {
        void writeStorage(core::BinaryWriter& writer, const world::PalettedStorage& storage) {
            writer.u8(static_cast<std::uint8_t>((storage.bits() << 1) | 1));  // 1: мережевий формат
            for (const auto word : storage.words()) {
                writer.le(word);
            }
            if (storage.bits() != 0) {  // для одного блока розмір палітри не пишеться
                writer.varint(static_cast<std::int64_t>(storage.palette().size()));
            }
            for (const auto block : storage.palette()) {
                writer.varint(block);
            }
        }
    }  // namespace

    std::vector<std::uint8_t> encodeChunk(const world::Chunk& chunk) {
        core::BinaryWriter writer;

        int y = world::Chunk::MIN_Y / world::Chunk::SIZE;  // найнижчий куб: -4
        for (const auto& storage : chunk.subChunks()) {
            writer.u8(9);  // версія
            writer.u8(1);  // один шар: блоки
            writer.u8(static_cast<std::uint8_t>(y));
            writeStorage(writer, storage);
            ++y;
        }

        writer.u8(1);      // біом: одне значення
        writer.varint(1);  // plains
        for (int i = 1; i < world::Chunk::SUB_CHUNKS; ++i) {
            writer.u8(0xff);  // як попередній
        }
        writer.u8(0);  // border blocks
        return writer.data();
    }

    const std::vector<std::uint8_t>& flatChunkPayload() {
        static const auto payload = encodeChunk(world::makeFlatChunk());
        return payload;
    }
}  // namespace gc::server
