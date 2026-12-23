#pragma once

#include <cstdint>
#include <memory>
#include <mutex>
#include <stop_token>
#include <thread>
#include <vector>

#include "Session.hpp"
#include "TickStats.hpp"

namespace gc::server {

    class Server {
    public:
        void addSession(std::shared_ptr<Session> session);
        void start();
        void stop();
        void tick();

    private:
        void run(std::stop_token token);

        std::uint64_t tickCount_ = 0;

        std::mutex mutex_;
        std::vector<std::shared_ptr<Session>> sessions_;
        // останнім: знищується першим і чекає потік, поки mutex_ і sessions_ ще живі
        TickStats tickStats_;
        std::jthread thread_;
    };

}  // namespace gc::server
