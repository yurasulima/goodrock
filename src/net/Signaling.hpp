#pragma once

#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include <asio.hpp>

#include "Connection.hpp"
#include "identity.hpp"
#include "server/Server.hpp"

namespace gc::net {

    // HTTP: статус сервера та обмін SDP
    class Signaling {
    public:
        Signaling(server::Server& server, const std::string& keyPath);

        // блокує потік і приймає з'єднання
        void run(std::uint16_t port);

    private:
        void handle(asio::ip::tcp::socket socket);
        void join(asio::ip::tcp::socket& socket, const std::string& offer);

        server::Server& server_;
        const ServerIdentity identity_;
        std::mutex mutex_;
        std::vector<std::shared_ptr<Connection>> connections_;
    };

}  // namespace gc::net
