#pragma once

#include <memory>
#include <mutex>
#include <rtc/rtc.hpp>
#include <string>
#include <vector>

#include "server/Session.hpp"

namespace gc::net {

    // Одне WebRTC-з'єднання з гравцем
    class Connection : public std::enable_shared_from_this<Connection> {
    public:
        Connection();
        ~Connection();

        // Приймає SDP offer клієнта, повертає SDP answer
        std::string answer(const std::string& offer);

        std::shared_ptr<server::Session> session() const {
            return session_;
        }
        bool isClosed() const {
            return session_->isClosed();
        }

    private:
        void addChannel(std::shared_ptr<rtc::DataChannel> channel);

        std::shared_ptr<server::Session> session_ = std::make_shared<server::Session>();
        std::mutex mutex_;
        std::vector<std::shared_ptr<rtc::DataChannel>> channels_;
        std::shared_ptr<rtc::PeerConnection> peer_;
    };

}  // namespace gc::net
