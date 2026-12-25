#pragma once

#include <mutex>
#include <unordered_map>

#include "KeyValueStore.hpp"

namespace gc::storage {
    // живе лише в пам'яті: для тестів і бенчів
    class MemoryStore final : public KeyValueStore {
    public:
        std::optional<Bytes> get(const std::string& key) const override {
            std::lock_guard lock{mutex_};
            const auto it = records_.find(key);
            return it == records_.end() ? std::nullopt : std::optional{it->second};
        }

        void put(const std::vector<Record>& records) override {
            std::lock_guard lock{mutex_};
            for (const auto& [key, value] : records) {
                records_[key] = value;
            }
        }

    private:
        mutable std::mutex mutex_;
        std::unordered_map<std::string, Bytes> records_;
    };
}  // namespace gc::storage
