#pragma once

#include <spdlog/spdlog.h>

#include <cstddef>
#include <exception>
#include <mutex>
#include <optional>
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
            if (pending_.size() >= MAX_PENDING || blocks.chunk(cx, cz) || failed_.contains({cx, cz}) ||
                !pending_.emplace(cx, cz).second) {
                return;
            }
            executor.silent_async([this, cx, cz] {
                std::optional<Chunk> chunk;  // порожній, якщо база не віддала чанк
                try {
                    chunk = source_.load(cx, cz);
                } catch (const std::exception& e) {
                    spdlog::error("чанк {} {} не завантажився, до перезапуску його не буде: {}", cx, cz, e.what());
                }
                std::lock_guard lock{mutex_};
                ready_.push_back({cx, cz, std::move(chunk)});
            });
        }

        void collect(BlockStorage& blocks) {
            std::vector<Ready> ready;
            {
                std::lock_guard lock{mutex_};
                ready.swap(ready_);
            }
            for (auto& [cx, cz, chunk] : ready) {
                if (chunk) {
                    blocks.insert(cx, cz, std::move(*chunk));
                } else {
                    failed_.emplace(cx, cz);
                }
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
            std::optional<Chunk> chunk;
        };

        ChunkSource source_;
        std::set<std::pair<int, int>> pending_;
        std::set<std::pair<int, int>> failed_;  // не питаємо знову, щоб не сипати помилками щотіка
        std::mutex mutex_;
        std::vector<Ready> ready_;
    };
}  // namespace gc::world
