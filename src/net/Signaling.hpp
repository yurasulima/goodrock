#pragma once

#include <asio.hpp>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "Connection.hpp"
#include "MicrosoftKeys.hpp"
#include "ServerIdentity.hpp"
#include "server/Server.hpp"

namespace gc::net {

    // HTTP: статус сервера та обмін SDP
    class Signaling {
    public:
        Signaling(server::Server& server, const std::string& keyPath, std::string motd);

        // чекає, поки завершаться потоки клієнтів
        ~Signaling();

        // блокує потік і приймає з'єднання; onListening викликає один раз, коли порт уже відкрито
        void run(std::uint16_t port, const std::function<void()>& onListening);

    private:
        // свій io_context на клієнта, щоб обмежувати читання за часом
        struct Client {
            asio::io_context io;
            asio::ip::tcp::socket socket{io};
        };

        void handle(Client& client);
        void join(asio::ip::tcp::socket& socket, const std::string& offer);

        server::Server& server_;
        const ServerIdentity identity_;
        const std::string motd_;
        MicrosoftKeys keys_;
        std::mutex mutex_;
        std::condition_variable finished_;
        std::size_t activeClients_ = 0;  // під mutex_
        std::vector<std::shared_ptr<Connection>> connections_;
    };

}  // namespace gc::net
