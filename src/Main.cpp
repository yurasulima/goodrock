#include <spdlog/async.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/spdlog.h>

#include <cstdint>
#include <exception>
#include <memory>
#include <string>
#include <string_view>

#include "net/Signaling.hpp"
#include "server/Server.hpp"
#include "storage/RocksDbStore.hpp"
#include "world/gen/Generator.hpp"

namespace {
    constexpr std::uint32_t SEED = 111;

    // Кожен генератор має свою папку, інакше на межі старих і нових чанків були б обриви.
    // "hills" лишається у звичній world_data, де вже є збережений світ
    std::string worldFolder(std::string_view generator) {
        return generator == "hills" ? "world_data" : "world_data_" + std::string{generator};
    }
}  // namespace

// Назву генератора можна дати першим параметром: server.exe hills
int main(int argc, char** argv) {
    // друкує окремий потік, гра на консоль не чекає
    spdlog::set_default_logger(spdlog::create_async_nb<spdlog::sinks::stdout_color_sink_mt>("Server"));

    int code = 0;
    try {
        const std::string_view name = argc > 1 ? argv[1] : "hills";
        const auto generator = gc::world::makeGenerator(name, SEED);
        spdlog::info("генератор {}, світ у папці {}", name, worldFolder(name));

        gc::server::Server server{std::make_shared<gc::storage::RocksDbStore>(worldFolder(name)), generator};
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
