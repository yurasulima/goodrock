#include <spdlog/async.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/spdlog.h>

#include <exception>

#include "net/Signaling.hpp"
#include "server/Server.hpp"
#include <memory>
#include "storage/RocksDbStore.hpp"
int main() {
    // друкує окремий потік, гра на консоль не чекає
    spdlog::set_default_logger(
        spdlog::create_async_nb<spdlog::sinks::stdout_color_sink_mt>("Server"));

    int code = 0;
    try {
        gc::server::Server server{std::make_shared<gc::storage::RocksDbStore>("world_data")};
        server.spawnMobs(100);
        server.start();

        gc::net::Signaling signaling{server, "server_key.pem"};
        signaling.run(10000);
    } catch (const std::exception& e) {
        spdlog::critical("сервер зупинено: {}", e.what());
        code = 1;
    }
    spdlog::shutdown();  // додрукувати все, що лишилося в черзі
    return code;
}