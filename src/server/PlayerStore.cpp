#include "PlayerStore.hpp"

#include <spdlog/spdlog.h>

#include <chrono>
#include <exception>

namespace gc::server {
    game::PlayerData PlayerStore::load(const std::string& xuid) {
        const auto key = game::playerKey(xuid);
        if (const auto it = latest_.find(key); it != latest_.end()) {
            return game::unpackPlayer(it->second);
        }
        const auto data = store_->get(key);
        if (data) {
            return game::unpackPlayer(*data);
        }
        auto player = game::newPlayer();
        player.position = spawn_;
        return player;
    }

    void PlayerStore::save(const std::string& xuid, const game::PlayerData& player) {
        const auto key = game::playerKey(xuid);
        auto data = game::packPlayer(player);
        auto& latest = latest_[key];
        if (latest != data) {  // стоїть на місці: писати нічого
            latest = std::move(data);
            changed_.insert(key);
        }
    }

    void PlayerStore::update(tf::Executor& executor) {
        if (running_) {
            if (running_->wait_for(std::chrono::seconds{0}) != std::future_status::ready) {
                return;  // попередній запис ще триває
            }
            if (!running_->get()) {
                changed_.insert(writing_.begin(), writing_.end());  // не вийшло: спробуємо ще раз
            }
            running_.reset();
        }
        if (changed_.empty()) {
            return;
        }

        writing_.assign(changed_.begin(), changed_.end());
        changed_.clear();
        std::vector<storage::Record> records;
        for (const auto& key : writing_) {
            records.push_back({key, latest_.at(key)});
        }
        running_ = executor.async([store = store_, records = std::move(records)] {
            try {
                store->put(records);
                return true;
            } catch (const std::exception& e) {
                spdlog::error("не вдалося зберегти гравців: {}", e.what());
                return false;
            }
        });
    }
}  // namespace gc::server
