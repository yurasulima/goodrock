#pragma once

#include <cstddef>
#include <mutex>
#include <set>
#include <taskflow/core/executor.hpp>
#include <utility>
#include <vector>

#include "BlockStorage.hpp"
#include "ChunkSource.hpp"

namespace gc::world {
    // готує чанки у фоні, щоб ігровий потік не чекав
    class ChunkLoader {
    public:
        explicit ChunkLoader(ChunkSource source) : source_{std::move(source)} {}

        void request(tf::Executor& executor, const BlockStorage& blocks, int cx, int cz) {
            if (pending_.size() >= MAX_PENDING || blocks.chunk(cx, cz) || !pending_.emplace(cx, cz).second) {
                return;
            }
            executor.silent_async([this, cx, cz] {
                const auto chunk = source_.load(cx, cz);
                std::lock_guard lock{mutex_};
                ready_.push_back({cx, cz, chunk});
            });
        }

        void collect(BlockStorage& blocks) {
            std::vector<Ready> ready;
            {
                std::lock_guard lock{mutex_};
                ready.swap(ready_);
            }
            for (const auto& [cx, cz, chunk] : ready) {
                blocks.insert(cx, cz, chunk);
                pending_.erase({cx, cz});
            }
        }

        std::size_t pending() const {
            return pending_.size();
        }

    private:
        static constexpr std::size_t MAX_PENDING = 64;  // більше чанків одразу не беремо

        struct Ready {
            int cx, cz;
            Chunk chunk;
        };

        ChunkSource source_;
        std::set<std::pair<int, int>> pending_;
        std::mutex mutex_;
        std::vector<Ready> ready_;
    };
}  // namespace gc::world
