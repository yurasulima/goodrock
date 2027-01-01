#include <spdlog/async.h>
#include <spdlog/pattern_formatter.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/spdlog.h>

#include <chrono>
#include <ctime>
#include <exception>
#include <filesystem>
#include <memory>
#include <random>
#include <string_view>
#include <utility>

#include "core/Process.hpp"
#include "core/Threads.hpp"
#include "game/PlayerData.hpp"
#include "mod/LoadedMod.hpp"
#include "mod/ModRegistry.hpp"
#include "net/Signaling.hpp"
#include "protocol/Constants.hpp"
#include "server/Server.hpp"
#include "server/ServerSettings.hpp"
#include "storage/RocksDbStore.hpp"
#include "world/gen/Generator.hpp"

namespace {
    // рівень великими літерами: сам spdlog уміє лише маленькими
    class LevelName final : public spdlog::custom_flag_formatter {
    public:
        void format(const spdlog::details::log_msg& message, const std::tm&, spdlog::memory_buf_t& output) override {
            const auto name = nameOf(message.level);
            output.append(name.data(), name.data() + name.size());
        }
        std::unique_ptr<custom_flag_formatter> clone() const override {
            return std::make_unique<LevelName>();
        }

    private:
        static std::string_view nameOf(spdlog::level::level_enum level) {
            switch (level) {
                case spdlog::level::trace:
                    return "TRACE";
                case spdlog::level::debug:
                    return "DEBUG";
                case spdlog::level::info:
                    return "INFO";
                case spdlog::level::warn:
                    return "WARN";
                case spdlog::level::err:
                    return "ERROR";
                case spdlog::level::critical:
                    return "CRITICAL";
                default:
                    return "?";
            }
        }
    };

    // 02:35:48.314 INFO [Server] текст
    void setupLogs() {
        // друкує окремий потік, гра на консоль не чекає
        spdlog::set_default_logger(spdlog::create_async_nb<spdlog::sinks::stdout_color_sink_mt>("Server"));
        auto formatter = std::make_unique<spdlog::pattern_formatter>();
        formatter->add_flag<LevelName>('*').set_pattern("%H:%M:%S.%e %^%*%$ [%n] %v");  // %^ і %$: межі кольору
        spdlog::set_formatter(std::move(formatter));
    }

#ifdef NDEBUG
    constexpr std::string_view CONFIGURATION = "Release";
#else
    constexpr std::string_view CONFIGURATION = "Debug";
#endif

    // той самий порядок рядків, що й у ванільного сервера
    void describe(const gc::server::ServerSettings& settings, const gc::server::WorldInfo& world) {
        const bool creative = gc::game::newPlayer().mode == gc::game::GameMode::CREATIVE;
        spdlog::info("Світ: {}", settings.world);
        spdlog::info("Генератор: {}", world.generator);
        spdlog::info("Сід: {}", world.seed);
        spdlog::info("Режим гри: {}", creative ? "творчість" : "виживання");
    }
}  // namespace

int main() {
    using Clock = std::chrono::steady_clock;
    const auto startedAt = Clock::now();
    setupLogs();
    gc::core::nameThread("main");
    gc::core::catchShutdown();
    spdlog::info("Запуск сервера");
    spdlog::info("Версія: {}", gc::protocol::GAME_VERSION);
    spdlog::info("Збірка: {}", CONFIGURATION);

    int code = 0;
    try {
        const auto settings = gc::server::loadSettings("server.json");
        gc::world::Generators generators;
        auto mods = gc::mod::registerMods(gc::mod::loadMods("mods"), generators);
        const bool isNew = !std::filesystem::exists(settings.world);
        if (isNew) {
            // помилка в назві генератора має зупинити нас раніше, ніж з'явиться папка світу
            generators.make(settings.generator, settings.seed);
        }
        auto store = std::make_shared<gc::storage::RocksDbStore>(settings.world);
        const auto info = gc::server::openWorld(*store, settings, isNew);
        describe(settings, info);

        gc::server::Server server{store, generators.make(info.generator, info.seed),
                                  std::random_device{}()};
        server.setMaxPlayers(settings.maxPlayers);
        server.setAnyPortalShape(settings.anyPortalShape);
        server.spawnMobs(settings.mobs);
        for (auto& mod : mods) {
            server.addMod(std::move(mod));
        }
        server.start();

        gc::net::Signaling signaling{server, "server_key.pem", settings.motd};
        signaling.run(settings.port, [&] {
            const std::chrono::duration<double> passed = Clock::now() - startedAt;
            spdlog::info("Порт: {}", settings.port);
            spdlog::info("Сервер запущено за {:.3f} с", passed.count());
        });

        spdlog::info("Зупинка: зберігаю світ і гравців");
        server.stop();
        spdlog::info("Сервер зупинено");
        code = server.crashed() ? 1 : 0;
    } catch (const std::exception& e) {
        spdlog::critical("сервер зупинено: {}", e.what());
        code = 1;
    }
    spdlog::shutdown();  // додрукувати все, що лишилося в черзі
    return code;
}
