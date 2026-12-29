#include "ChunkEncoder.hpp"

#include <variant>

#include "core/BinaryStream.hpp"
#include "protocol/Constants.hpp"
#include "world/FlatChunk.hpp"
#include "world/item/Items.hpp"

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
        if (std::holds_alternative<world::EnderChest>(entity)) {
            return "EnderChest";
        }
        if (std::holds_alternative<world::ItemFrame>(entity)) {
            return "ItemFrame";
        }
        if (std::holds_alternative<world::Sign>(entity)) {
            return "Sign";
        }
        return std::holds_alternative<world::Furnace>(entity) ? "Furnace" : "Chest";
    }

    std::optional<protocol::ChestPair> pairFor(const world::BlockEntity& entity, int x, int z) {
        const auto* container = std::get_if<world::Container>(&entity);
        if (!container || !container->isPaired()) {
            return std::nullopt;
        }
        return protocol::ChestPair{.x = x + container->pairX, .z = z + container->pairZ};
    }

    std::optional<protocol::FramedItem> framedIn(const world::BlockEntity& entity) {
        const auto* frame = std::get_if<world::ItemFrame>(&entity);
        if (!frame || frame->slots[0].empty()) {
            return std::nullopt;
        }
        const auto& stack = frame->slots[0];
        const auto* item = world::items().find(stack.id);
        if (!item) {
            return std::nullopt;
        }
        return protocol::FramedItem{.name = item->name,
                                    .damage = stack.damage,
                                    .map = stack.map,
                                    .degrees = static_cast<float>(frame->turns) * 45.f};
    }

    std::optional<std::string> textOf(const world::BlockEntity& entity) {
        const auto* sign = std::get_if<world::Sign>(&entity);
        return sign ? std::optional{sign->text} : std::nullopt;
    }

    std::vector<std::uint8_t> encodeChunk(const world::Chunk& chunk, int cx, int cz) {
        // клієнту обіцяно саме стільки кубів, інакше він прочитає чанк неправильно
        static_assert(protocol::SENT_SUB_CHUNKS == world::Chunk::SUB_CHUNKS);
        core::BinaryWriter writer;

        for (int cube = 0; cube < world::Chunk::SUB_CHUNKS; ++cube) {
            const auto liquid = chunk.liquids().find(cube);
            const bool wet = liquid != chunk.liquids().end();
            writer.u8(9);            // версія
            writer.u8(wet ? 2 : 1);  // скільки шарів: блоки, а за ними вода
            writer.u8(static_cast<std::uint8_t>(world::Chunk::MIN_Y / world::Chunk::SIZE + cube));  // від -4
            writeStorage(writer, chunk.subChunks()[cube]);
            if (wet) {
                writeStorage(writer, liquid->second);
            }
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
            protocol::writeBlockEntity(writer, nameOf(entity), x, local.y, z, pairFor(entity, x, z),
                                       framedIn(entity),
                                       textOf(entity));
        }
        return writer.data();
    }

    const std::vector<std::uint8_t>& flatChunkPayload() {
        static const auto payload = encodeChunk(world::makeFlatChunk());
        return payload;
    }
}  // namespace gc::server

