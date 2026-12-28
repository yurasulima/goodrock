#include "MapStore.hpp"

#include <spdlog/spdlog.h>

#include <chrono>
#include <exception>
#include <stdexcept>
#include <string>
#include <vector>

namespace gc::server {
    namespace {
        constexpr std::uint8_t VERSION = 1;  // збільшити, якщо зміниться формат

        std::string mapKey(std::int64_t id) {
            return "map:" + std::to_string(id);
        }

        storage::Bytes pack(const game::Maps::Pixels& pixels) {
            storage::Bytes data;
            data.reserve(1 + pixels.size());
            data.push_back(VERSION);
            data.insert(data.end(), pixels.begin(), pixels.end());
            return data;
        }

        game::Maps::Pixels unpack(const storage::Bytes& data) {
            if (data.size() != 1 + game::Maps::BYTES || data.front() != VERSION) {
                throw std::runtime_error("зіпсований запис або невідома версія");
            }
            return {data.begin() + 1, data.end()};
        }
    }  // namespace

    std::optional<game::Maps::Pixels> MapStore::load(std::int64_t id) const {
        try {
            const auto data = store_->get(mapKey(id));
            return data ? std::optional{unpack(*data)} : std::nullopt;
        } catch (const std::exception& e) {
            spdlog::error("картинка мапи {} не прочиталася: {}", id, e.what());
            return std::nullopt;
        }
    }

    void MapStore::update(tf::Executor& executor, game::Maps& maps) {
        if (running_) {
            if (running_->wait_for(std::chrono::seconds{0}) != std::future_status::ready) {
                return;  // попередній запис ще триває
            }
            if (!running_->get()) {
                changed_.insert(writing_.begin(), writing_.end());  // не вийшло: спробуємо ще раз
            }
            running_.reset();
        }
        changed_.merge(maps.takeUnsaved());
        if (changed_.empty()) {
            return;
        }

        writing_ = std::exchange(changed_, {});
        std::vector<storage::Record> records;
        for (const auto id : writing_) {
            records.push_back({mapKey(id), pack(*maps.find(id))});
        }
        running_ = executor.async([store = store_, records = std::move(records)] {
            try {
                store->put(records);
                return true;
            } catch (const std::exception& e) {
                spdlog::error("не вдалося зберегти картинки мап: {}", e.what());
                return false;
            }
        });
    }
}  // namespace gc::server
