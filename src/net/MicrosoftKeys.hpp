#pragma once

#include <chrono>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>

#include "PlayerToken.hpp"

namespace gc::net {
    using KeyMap = std::map<std::string, PublicKey>;

    // розбирає список ключів {"keys":[{"kid":...,"n":...,"e":...}]}
    KeyMap parseKeys(std::string_view text);

    // публічні ключі, якими Microsoft підписує токени гравців; можна кликати з різних потоків
    class MicrosoftKeys {
    public:
        // якщо ключа ще немає, завантажує свіжий список
        PublicKey find(const std::string& keyId);

    private:
        std::mutex mutex_;
        KeyMap keys_;
        std::optional<std::chrono::steady_clock::time_point> lastDownload_;
    };
}  // namespace gc::net
