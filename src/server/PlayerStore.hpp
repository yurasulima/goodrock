#pragma once

#include <future>
#include <memory>
#include <optional>
#include <string>
#include <taskflow/taskflow.hpp>
#include <unordered_map>
#include <unordered_set>
#include <utility>

#include "game/PlayerData.hpp"
#include "storage/KeyValueStore.hpp"

namespace gc::server {
    // дані гравців: читає одразу, записує у фоні. Лише під замком Server
    class PlayerStore {
    public:
        explicit PlayerStore(std::shared_ptr<storage::KeyValueStore> store, core::Vec3 spawn = game::SPAWN)
            : store_{std::move(store)}, spawn_{spawn} {}

        // std::exception, якщо дані є, але не читаються
        game::PlayerData load(const std::string& xuid);
        void save(const std::string& xuid, const game::PlayerData& player);
        void update(tf::Executor& executor);  // відправляє зміни на диск

    private:
        std::shared_ptr<storage::KeyValueStore> store_;
        core::Vec3 spawn_;  // де з'являються ті, хто зайшов уперше
        std::unordered_map<std::string, storage::Bytes> latest_;  // найсвіжіші дані, можливо ще не на диску
        std::unordered_set<std::string> changed_;   // ключі, які треба записати
        std::vector<std::string> writing_;          // ключі, які пишуться зараз
        std::optional<std::future<bool>> running_;  // true, якщо записалося
    };
}  // namespace gc::server
