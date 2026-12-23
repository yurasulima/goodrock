#pragma once

#include <cstdint>
#include <memory>
#include <mutex>
#include <stop_token>
#include <thread>
#include <vector>

#include "Session.hpp"

namespace gc::server {

    class Server {
    public:
        void addSession(std::shared_ptr<Session> session);
        void start();
        void stop();

    private:
        void run(std::stop_token token);
        void tick();

        std::uint64_t tickCount_ = 0;

        std::mutex mutex_;
        std::vector<std::shared_ptr<Session>> sessions_;
        // останнім: знищується першим і чекає потік, поки mutex_ і sessions_ ще живі
        std::jthread thread_;
    };

}  // namespace gc::server
