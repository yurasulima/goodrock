#pragma once

#include <memory>
#include <utility>

#include "Chunk.hpp"
#include "storage/KeyValueStore.hpp"

namespace gc::world {
    // звідки береться чанк: зі сховища, а якщо його там немає, з генератора
    class ChunkSource {
    public:
        ChunkSource() = default;  // лише генератор
        explicit ChunkSource(std::shared_ptr<storage::KeyValueStore> store) : store_{std::move(store)} {}

        Chunk load(int cx, int cz) const;  // з будь-якого потоку

    private:
        std::shared_ptr<storage::KeyValueStore> store_;
    };
}  // namespace gc::world
