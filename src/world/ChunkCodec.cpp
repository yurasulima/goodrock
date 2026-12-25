#include "ChunkCodec.hpp"

#include <stdexcept>
#include <utility>

#include "core/BinaryStream.hpp"

namespace gc::world {
    namespace {
        constexpr std::uint8_t VERSION = 1;  // збільшити, якщо зміниться формат
    }

    std::string chunkKey(int cx, int cz) {
        return "chunk:" + std::to_string(cx) + ":" + std::to_string(cz);
    }

    std::vector<std::uint8_t> packChunk(const Chunk& chunk) {
        core::BinaryWriter w;
        w.u8(VERSION);
        for (const auto& storage : chunk.subChunks()) {
            w.u8(static_cast<std::uint8_t>(storage.bits()));
            w.varuint(storage.palette().size());
            for (const auto block : storage.palette()) {
                w.i32(block);
            }
            for (const auto word : storage.words()) {
                w.le(word);
            }
        }
        return w.data();
    }

    Chunk unpackChunk(std::span<const std::uint8_t> data) {
        core::BinaryReader r{data};
        if (r.u8() != VERSION) {
            throw std::runtime_error("невідома версія чанка");
        }
        std::vector<PalettedStorage> subChunks;
        for (int i = 0; i < Chunk::SUB_CHUNKS; ++i) {
            const int bits = r.u8();
            const auto paletteSize = r.varuint();
            if (paletteSize > PalettedStorage::VOLUME) {
                throw std::runtime_error("завелика палітра");
            }
            std::vector<std::int32_t> palette(paletteSize);
            for (auto& block : palette) {
                block = r.i32();
            }
            std::vector<std::uint32_t> words(PalettedStorage::wordCount(bits));
            for (auto& word : words) {
                word = r.le<std::uint32_t>();
            }
            subChunks.emplace_back(bits, std::move(palette), std::move(words));
        }
        return Chunk{std::move(subChunks)};
    }
}  // namespace gc::world
