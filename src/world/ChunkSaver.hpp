#pragma once

#include <future>
#include <memory>
#include <optional>
#include <taskflow/taskflow.hpp>
#include <utility>

#include "BlockStorage.hpp"
#include "storage/KeyValueStore.hpp"

namespace gc::world {
    // записує змінені чанки у фоні, по одному запису за раз
    class ChunkSaver {
    public:
        explicit ChunkSaver(std::shared_ptr<storage::KeyValueStore> store) : store_{std::move(store)} {}

        void update(tf::Executor& executor, BlockStorage& blocks);  // ігровий потік

    private:
        std::shared_ptr<storage::KeyValueStore> store_;
        std::optional<std::future<bool>> running_;  // true, якщо записалося
    };
}  // namespace gc::world
