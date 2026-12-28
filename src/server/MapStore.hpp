#pragma once

#include <cstdint>
#include <future>
#include <memory>
#include <optional>
#include <taskflow/taskflow.hpp>
#include <unordered_set>
#include <utility>

#include "game/Maps.hpp"
#include "storage/KeyValueStore.hpp"

namespace gc::server {
    // картинки мап у базі світу: читає одразу, записує у фоні. Лише під замком Server
    class MapStore {
    public:
        explicit MapStore(std::shared_ptr<storage::KeyValueStore> store) : store_{std::move(store)} {}

        // nullopt, якщо такої картинки немає або вона не читається
        std::optional<game::Maps::Pixels> load(std::int64_t id) const;
        void update(tf::Executor& executor, game::Maps& maps);  // відправляє нові картинки на диск

    private:
        std::shared_ptr<storage::KeyValueStore> store_;
        std::unordered_set<std::int64_t> changed_;  // номери, які треба записати
        std::unordered_set<std::int64_t> writing_;  // номери, які пишуться зараз
        std::optional<std::future<bool>> running_;  // true, якщо записалося
    };
}  // namespace gc::server
