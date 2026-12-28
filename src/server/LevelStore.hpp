#pragma once

#include <cstdint>
#include <future>
#include <memory>
#include <optional>
#include <taskflow/taskflow.hpp>
#include <utility>

#include "storage/KeyValueStore.hpp"

namespace gc::server {
    // те, що одне на весь світ; сюди ж підуть погода й правила гри
    struct LevelData {
        std::int64_t time = 0;
    };

    // Дані світу: читає одразу, записує у фоні. Лише під замком Server
    class LevelStore {
    public:
        static constexpr const char* KEY = "level";

        explicit LevelStore(std::shared_ptr<storage::KeyValueStore> store) : store_{std::move(store)} {}

        // Новий світ отримує початкові дані. Так само й зіпсований запис, але його копія лишається в базі
        LevelData load() const;
        // якщо попередній запис ще триває, пропускає: наступного разу запишуться свіжіші дані
        void save(tf::Executor& executor, const LevelData& level);

    private:
        std::shared_ptr<storage::KeyValueStore> store_;
        std::optional<std::future<void>> running_;
    };
}  // namespace gc::server
