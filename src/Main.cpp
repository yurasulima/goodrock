#include <spdlog/spdlog.h>

#include <exception>
#include <atomic>
#include "net/Signaling.hpp"
#include "server/Server.hpp"

int main() {
    try {
        gc::server::Server server;
        server.spawnMobs(100);
        server.start();

        gc::net::Signaling signaling{server, "server_key.pem"};
        signaling.run(19132);
    } catch (const std::exception& e) {
        spdlog::critical("сервер зупинено: {}", e.what());
        return 1;
    }
}
