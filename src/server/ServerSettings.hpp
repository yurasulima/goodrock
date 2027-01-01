#pragma once

#include <cstdint>
#include <filesystem>
#include <string>

#include "storage/KeyValueStore.hpp"

namespace gc::server {

    struct ServerSettings {
        std::string world = "world_data";  // папка світу
        std::string generator = "hills";   // лише для нового світу
        std::uint32_t seed = 111;          // лише для нового світу
        int mobs = 0;
        std::uint16_t port = 10000;
        std::string motd = "goodcore";  // назва в списку серверів
        int maxPlayers = 10;
        bool anyPortalShape = false;  // портал у рамці будь-якої форми, а не лише прямокутній
    };

    // Немає файла: створює його зі значеннями за замовчуванням. Немає поля: бере значення за замовчуванням.
    // std::runtime_error, якщо у файлі помилка
    ServerSettings loadSettings(const std::filesystem::path& file);

    // що світ пам'ятає про себе сам, лежить у його базі
    struct WorldInfo {
        std::string generator;
        std::uint32_t seed;
    };

    // Новий світ бере генератор і сід із налаштувань і запам'ятовує їх, старий бере свої
    WorldInfo openWorld(storage::KeyValueStore& store, const ServerSettings& settings, bool isNew);
}  // namespace gc::server