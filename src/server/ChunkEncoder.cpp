#include "ChunkEncoder.hpp"

#include <variant>

#include "core/BinaryStream.hpp"
#include "protocol/Constants.hpp"
#include "world/FlatChunk.hpp"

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

    std::string_view nameOf(const world::BlockEntity& entity) {
        return std::holds_alternative<world::Furnace>(entity) ? "Furnace" : "Chest";
    }

    std::optional<protocol::ChestPair> pairFor(const world::BlockEntity& entity, int x, int z) {
        const auto* container = std::get_if<world::Container>(&entity);
        if (!container || !container->isPaired()) {
            return std::nullopt;
        }
        return protocol::ChestPair{.x = x + container->pairX, .z = z + container->pairZ};
    }

    std::vector<std::uint8_t> encodeChunk(const world::Chunk& chunk, int cx, int cz) {
        // клієнту обіцяно саме стільки кубів, інакше він прочитає чанк неправильно
        static_assert(protocol::SENT_SUB_CHUNKS == world::Chunk::SUB_CHUNKS);
        core::BinaryWriter writer;

        int cubeY = world::Chunk::MIN_Y / world::Chunk::SIZE;  // найнижчий куб: -4
        for (const auto& storage : chunk.subChunks()) {
            writer.u8(9);  // версія
            writer.u8(1);  // один шар: блоки
            writer.u8(static_cast<std::uint8_t>(cubeY));
            writeStorage(writer, storage);
            ++cubeY;
        }

        writer.u8(1);      // біом: одне значення
        writer.varint(1);  // plains
        for (int i = 1; i < world::Chunk::SUB_CHUNKS; ++i) {
            writer.u8(0xff);  // як попередній
        }
        writer.u8(0);  // border blocks
        for (const auto& [cell, entity] : chunk.entities()) {
            const auto local = world::Chunk::positionOf(cell);
            const int x = cx * 16 + local.x;
            const int z = cz * 16 + local.z;
            protocol::writeBlockEntity(writer, nameOf(entity), x, local.y, z, pairFor(entity, x, z));
        }
        return writer.data();
    }

    const std::vector<std::uint8_t>& flatChunkPayload() {
        static const auto payload = encodeChunk(world::makeFlatChunk());
        return payload;
    }
}  // namespace gc::server

