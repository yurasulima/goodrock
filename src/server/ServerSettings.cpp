#include "ServerSettings.hpp"

#include <spdlog/spdlog.h>

#include <format>
#include <fstream>
#include <limits>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <string_view>

namespace gc::server {
    namespace {
        using Json = nlohmann::ordered_json; // ordered: поля лишаються в тому порядку, у якому ми їх записали

        constexpr auto WORLD_KEY = "world"; // під цим ключем світ зберігає WorldInfo

        std::string readText(const Json &json, std::string_view name, const std::string &fallback) {
            const auto it = json.find(name);
            if (it == json.end()) {
                return fallback;
            }
            if (!it->is_string() || it->get<std::string>().empty()) {
                throw std::runtime_error(std::format("{} має бути непорожнім текстом у лапках", name));
            }
            return it->get<std::string>();
        }

        // ціле число від 0 до max
        template<class Number>
        Number readNumber(const Json &json, std::string_view name, Number fallback, Number max) {
            const auto it = json.find(name);
            if (it == json.end()) {
                return fallback;
            }
            if (!it->is_number_unsigned() || it->get<std::uint64_t>() > static_cast<std::uint64_t>(max)) {
                throw std::runtime_error(std::format("{} має бути цілим числом від 0 до {}", name, max));
            }
            return it->get<Number>();
        }

        bool readFlag(const Json &json, std::string_view name, bool fallback) {
            const auto it = json.find(name);
            if (it == json.end()) {
                return fallback;
            }
            if (!it->is_boolean()) {
                throw std::runtime_error(std::format("{} має бути true або false, без лапок", name));
            }
            return it->get<bool>();
        }

        std::uint32_t readSeed(const Json &json, std::uint32_t fallback) {
            return readNumber(json, "seed", fallback, std::numeric_limits<std::uint32_t>::max());
        }

        Json toJson(const ServerSettings &settings) {
            return {
                {"world", settings.world},
                {"generator", settings.generator},
                {"seed", settings.seed},
                {"mobs", settings.mobs},
                {"port", settings.port},
                {"motd", settings.motd},
                {"maxPlayers", settings.maxPlayers},
                {"anyPortalShape", settings.anyPortalShape}
            };
        }
    } // namespace
    // дописує у файл налаштування, яких там ще немає
    void addMissing(const std::filesystem::path &file, Json &json, const Json &known) {
        std::string added;
        for (const auto &[name, value]: known.items()) {
            if (!json.contains(name)) {
                json[name] = value;
                added += added.empty() ? name : ", " + name;
            }
        }
        if (added.empty()) {
            return;
        }
        if (std::ofstream{file} << json.dump(4) << '\n') {
            spdlog::info("{}: конфіг оновлено, додано {}", file.string(), added);
        } else {
            spdlog::warn("{}: не вдалося дописати {}", file.string(), added);
        }
    }

    ServerSettings loadSettings(const std::filesystem::path &file) {
        const ServerSettings defaults;
        if (!std::filesystem::exists(file)) {
            std::ofstream{file} << toJson(defaults).dump(4) << '\n';
            spdlog::info("створено {} із налаштуваннями за замовчуванням", file.string());
            return defaults;
        }
        try {
            auto json = Json::parse(std::ifstream{file});
            if (!json.is_object()) {
                throw std::runtime_error("усе має бути всередині { }");
            }
            const auto known = toJson(defaults);
            for (const auto &[name, value]: json.items()) {
                if (!known.contains(name)) {
                    spdlog::warn("{}: налаштування {} сервер не знає", file.string(), name);
                }
            }
            const ServerSettings settings{
                .world = readText(json, "world", defaults.world),
                .generator = readText(json, "generator", defaults.generator),
                .seed = readSeed(json, defaults.seed),
                .mobs = readNumber(json, "mobs", defaults.mobs, 10'000),
                .port = readNumber(json, "port", defaults.port, std::numeric_limits<std::uint16_t>::max()),
                .motd = readText(json, "motd", defaults.motd),
                .maxPlayers = readNumber(json, "maxPlayers", defaults.maxPlayers, 10'000),
                .anyPortalShape = readFlag(json, "anyPortalShape", defaults.anyPortalShape)
            };
            addMissing(file, json, known);
            return settings;
        } catch (const std::exception &e) {
            throw std::runtime_error(std::format("{}: {}", file.string(), e.what()));
        }
    }

    WorldInfo openWorld(storage::KeyValueStore &store, const ServerSettings &settings, bool isNew) {
        // світи, створені до появи WorldInfo, усі були такі
        const WorldInfo old{.generator = "hills", .seed = 111};

        if (const auto data = store.get(WORLD_KEY)) {
            const auto json = Json::parse(*data);
            WorldInfo info{.generator = readText(json, "generator", old.generator), .seed = readSeed(json, old.seed)};
            if (info.generator != settings.generator || info.seed != settings.seed) {
                spdlog::warn("світ {} створено з генератором {} і сідом {}, лишаю їх", settings.world, info.generator,
                             info.seed);
            }
            return info;
        }

        const auto info = isNew ? WorldInfo{.generator = settings.generator, .seed = settings.seed} : old;
        const auto text = Json{{"generator", info.generator}, {"seed", info.seed}}.dump();
        const storage::Record record{.key = WORLD_KEY, .value = {text.begin(), text.end()}};
        store.put({record});
        return info;
    }
} // namespace gc::server
