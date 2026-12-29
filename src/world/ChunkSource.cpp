#include "ChunkSource.hpp"

#include <spdlog/spdlog.h>

#include <exception>

#include "ChunkCodec.hpp"

namespace gc::world {
    Chunk ChunkSource::load(int cx, int cz) const {
        const auto data = store_ && generator_->keepsChanges() ? store_->get(chunkKey(cx, cz)) : std::nullopt;
        if (data) {
            try {
                return unpackChunk(*data);
            } catch (const std::exception& e) {
                store_->put({{.key = "broken:" + chunkKey(cx, cz), .value = *data}});
                spdlog::error("чанк {} {} не прочитався, копія лежить під ключем broken: {}", cx, cz, e.what());
            }
        }
        return generator_->generate(cx, cz);
    }
}  // namespace gc::world
