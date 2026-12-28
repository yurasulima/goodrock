#include "LevelStore.hpp"

#include <spdlog/spdlog.h>

#include <chrono>
#include <exception>
#include <span>
#include <stdexcept>
#include <string>

#include "core/BinaryStream.hpp"

namespace gc::server {
    namespace {
        constexpr std::uint8_t VERSION = 1;  // збільшити, якщо зміниться формат

        storage::Bytes pack(const LevelData& level) {
            core::BinaryWriter w;
            w.u8(VERSION);
            w.varint(level.time);
            return w.data();
        }

        LevelData unpack(std::span<const std::uint8_t> data) {
            core::BinaryReader r{data};
            if (r.u8() != VERSION) {
                throw std::runtime_error("невідома версія даних світу");
            }
            return {.time = r.varint()};
        }
    }  // namespace

    LevelData LevelStore::load() const {
        const auto data = store_->get(KEY);
        if (!data) {
            return {};
        }
        try {
            return unpack(*data);
        } catch (const std::exception& e) {
            store_->put({{.key = std::string{"broken:"} + KEY, .value = *data}});
            spdlog::error("дані світу не прочиталися, копія лежить під ключем broken:{}: {}", KEY, e.what());
            return {};
        }
    }

    void LevelStore::save(tf::Executor& executor, const LevelData& level) {
        if (running_ && running_->wait_for(std::chrono::seconds{0}) != std::future_status::ready) {
            return;
        }
        running_ = executor.async([store = store_, data = pack(level)] {
            try {
                store->put({{.key = KEY, .value = data}});
            } catch (const std::exception& e) {
                spdlog::error("не вдалося зберегти дані світу: {}", e.what());
            }
        });
    }
}  // namespace gc::server
