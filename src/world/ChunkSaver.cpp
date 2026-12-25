#include "ChunkSaver.hpp"

#include <spdlog/spdlog.h>

#include <chrono>
#include <exception>

#include "ChunkCodec.hpp"

namespace gc::world {
    void ChunkSaver::update(tf::Executor& executor, BlockStorage& blocks) {
        if (running_) {
            if (running_->wait_for(std::chrono::seconds{0}) != std::future_status::ready) {
                return;  // попередній запис ще триває
            }
            blocks.endSave(running_->get());
            running_.reset();
        }

        auto chunks = blocks.beginSave();
        if (chunks.empty()) {
            return;
        }
        running_ = executor.async([store = store_, chunks = std::move(chunks)] {
            try {
                std::vector<storage::Record> records;
                for (const auto& [cx, cz, chunk] : chunks) {
                    records.push_back({chunkKey(cx, cz), packChunk(chunk)});
                }
                store->put(records);
                spdlog::info("збережено чанків: {}", records.size());
                return true;
            } catch (const std::exception& e) {
                spdlog::error("не вдалося зберегти світ: {}", e.what());
                return false;
            }
        });
    }
}  // namespace gc::world
