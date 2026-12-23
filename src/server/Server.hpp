#pragma once

#include <cstdint>
#include <memory>
#include <mutex>
#include <stop_token>
#include <thread>
#include <vector>
#include <taskflow/taskflow.hpp>
#include <taskflow/algorithm/for_each.hpp>
#include "world/World.hpp"
#include "Session.hpp"
#include "TickStats.hpp"
#include <unordered_map>
namespace gc::server {

    struct PlayerLink {
        entt::entity entity;
        bool mobsSent = false;
    };


    class Server {
    public:
        void addSession(std::shared_ptr<Session> session);
        void spawnMobs(int count) { world_.spawnMobs(count); }
        void start();
        void stop();
        void tick();

    private:

        void run(std::stop_token token);
        std::unordered_map<Session*, PlayerLink> players_;
        std::uint64_t tickCount_ = 0;

        std::mutex mutex_;
        std::vector<std::shared_ptr<Session>> sessions_;
        // останнім: знищується першим і чекає потік, поки mutex_ і sessions_ ще живі
        TickStats tickStats_;
        tf::Executor executor_;
        ChunkCache chunkCache_;
        world::World world_;
        std::jthread thread_;
    };

}  // namespace gc::server
