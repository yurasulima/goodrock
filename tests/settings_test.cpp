#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_exception.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <string>
#include <string_view>

#include "server/ServerSettings.hpp"
#include "storage/MemoryStore.hpp"
#include "world/gen/Generator.hpp"

using namespace gc;
using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::MessageMatches;
using server::loadSettings;
using server::openWorld;
using server::ServerSettings;

namespace {
    // файл, який зникає разом із тестом
    struct SettingsFile {
        SettingsFile() {
            std::filesystem::remove(path);
        }
        explicit SettingsFile(std::string_view text) {
            std::ofstream{path} << text;
        }
        ~SettingsFile() {
            std::filesystem::remove(path);
        }

        std::filesystem::path path = std::filesystem::temp_directory_path() / "goodrock_settings_test.json";
    };
}  // namespace

TEST_CASE("налаштування: якщо файла немає, він створюється і читається назад") {
    const SettingsFile file;
    const auto created = loadSettings(file.path);
    REQUIRE(std::filesystem::exists(file.path));
    const auto read = loadSettings(file.path);
    CHECK(read.world == created.world);
    CHECK(read.generator == created.generator);
    CHECK(read.seed == created.seed);
    CHECK(read.mobs == created.mobs);
    CHECK(read.port == created.port);
    CHECK(read.motd == created.motd);
    CHECK(read.maxPlayers == created.maxPlayers);

    // у новому файлі видно всі налаштування
    std::ifstream input{file.path};
    const std::string text{std::istreambuf_iterator{input}, {}};
    for (const auto name : {"world", "generator", "seed", "mobs", "port", "motd", "maxPlayers"}) {
        CHECK_THAT(text, ContainsSubstring(name));
    }
}

TEST_CASE("налаштування: чого немає у файлі, те за замовчуванням") {
    const SettingsFile file{R"({"seed": 4294967295, "generator": "flat", "port": 10001, "невідоме": 1})"};
    const auto settings = loadSettings(file.path);
    CHECK(settings.seed == 4294967295);
    CHECK(settings.generator == "flat");
    CHECK(settings.port == 10001);
    CHECK(settings.world == "world_data");
}

TEST_CASE("налаштування: чого бракує, те дописується, решта файла лишається") {
    const SettingsFile file{R"({"port": 10001, "моє": [1, 2], "motd": "Мій сервер"})"};
    loadSettings(file.path);

    const auto read = [&file] {
        std::ifstream input{file.path};
        return std::string{std::istreambuf_iterator{input}, {}};
    };
    const auto text = read();
    const auto json = nlohmann::json::parse(text);
    CHECK(json["port"] == 10001);
    CHECK(json["motd"] == "Мій сервер");
    CHECK(json["моє"] == nlohmann::json{1, 2});
    CHECK(json["maxPlayers"] == ServerSettings{}.maxPlayers);
    CHECK(json["world"] == ServerSettings{}.world);
    CHECK(text.find("port") < text.find("world"));  // нове дописується в кінець

    loadSettings(file.path);  // вдруге дописувати нічого
    CHECK(read() == text);
}

TEST_CASE("налаштування: помилка у файлі зупиняє сервер, а файл лишається цілим") {
    for (const std::string_view text : {"", "[]", "{\"seed\": 1", R"({"seed": "111"})", R"({"seed": -1})",
                                        R"({"seed": 1.5})", R"({"seed": 4294967296})", R"({"world": ""})",
                                        R"({"generator": 5})", R"({"mobs": 10001})", R"({"port": 65536})",
                                        R"({"motd": ""})", R"({"maxPlayers": -1})"}) {
        CAPTURE(text);
        const SettingsFile file{text};
        CHECK_THROWS_AS(loadSettings(file.path), std::runtime_error);
        std::ifstream input{file.path};
        CHECK(std::string{std::istreambuf_iterator{input}, {}} == text);
    }
    const SettingsFile file{R"({"seed": "111"})"};
    CHECK_THROWS_MATCHES(loadSettings(file.path), std::runtime_error, MessageMatches(ContainsSubstring("seed")));
}

TEST_CASE("світ: новий бере генератор із налаштувань і більше його не міняє") {
    storage::MemoryStore store;
    const auto created = openWorld(store, ServerSettings{.world = "w", .generator = "flat", .seed = 7}, true);
    CHECK(created.generator == "flat");
    CHECK(created.seed == 7);

    const auto opened = openWorld(store, ServerSettings{.world = "w", .generator = "hills", .seed = 8}, false);
    CHECK(opened.generator == "flat");
    CHECK(opened.seed == 7);
}

TEST_CASE("світ: старий без запису лишається пагорбами") {
    storage::MemoryStore store;
    const auto info = openWorld(store, ServerSettings{.world = "w", .generator = "flat", .seed = 7}, false);
    CHECK(info.generator == "hills");
    CHECK(info.seed == 111);
}

TEST_CASE("невідомий генератор: помилка каже, які є") {
    CHECK_THROWS_MATCHES(world::makeGenerator("flet", 1), std::invalid_argument,
                         MessageMatches(ContainsSubstring("flet") && ContainsSubstring("hills")));
}
