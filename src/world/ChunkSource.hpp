#pragma once

#include <memory>
#include <utility>

#include "Chunk.hpp"
#include "gen/Generator.hpp"
#include "storage/KeyValueStore.hpp"

namespace gc::world {
    // звідки береться чанк: зі сховища, а якщо його там немає, з генератора
    class ChunkSource {
    public:
        // без аргументів: лише пагорби, нічого не зберігається
        explicit ChunkSource(std::shared_ptr<storage::KeyValueStore> store = nullptr,
                             std::shared_ptr<const Generator> generator = makeGenerator("hills", 111))
            : store_{std::move(store)}, generator_{std::move(generator)} {}

        Chunk load(int cx, int cz) const;  // з будь-якого потоку
        const Generator& generator() const {
            return *generator_;
        }

    private:
        std::shared_ptr<storage::KeyValueStore> store_;
        std::shared_ptr<const Generator> generator_;
    };
}  // namespace gc::world
