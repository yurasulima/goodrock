#include "ChunkSource.hpp"

#include <spdlog/spdlog.h>

#include <exception>

#include "ChunkCodec.hpp"
#include "TerrainGenerator.hpp"

namespace gc::world {
    Chunk ChunkSource::load(int cx, int cz) const {
        if (store_) {
            try {
                if (const auto data = store_->get(chunkKey(cx, cz))) {
                    return unpackChunk(*data);
                }
            } catch (const std::exception& e) {
                spdlog::error("чанк {} {} не прочитався, генерую новий: {}", cx, cz, e.what());
            }
        }
        return generateChunk(cx, cz);
    }
}  // namespace gc::world
