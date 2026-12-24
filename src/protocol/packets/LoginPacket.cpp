#include "LoginPacket.hpp"

#include <openssl/evp.h>

#include <algorithm>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace gc::protocol {
    namespace {
        using nlohmann::json;

        // base64 для адрес: '-' і '_' замість '+' і '/', без '=' у кінці
        std::string decodeBase64Url(std::string_view text) {
            constexpr std::string_view ALPHABET = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
            std::string out;
            std::uint32_t buffer = 0;
            int bits = 0;
            for (const char c : text) {
                const auto value = ALPHABET.find(c);
                if (value == std::string_view::npos) {
                    throw std::runtime_error("зіпсований base64");
                }
                buffer = (buffer << 6) | static_cast<std::uint32_t>(value);
                bits += 6;
                if (bits >= 8) {
                    bits -= 8;
                    out.push_back(static_cast<char>((buffer >> bits) & 0xff));
                }
            }
            return out;
        }

        // токен має вигляд «заголовок.дані.підпис», нам потрібні дані
        json tokenData(std::string_view token) {
            const auto first = token.find('.');
            const auto last = token.rfind('.');
            if (first == last) {
                throw std::runtime_error("зіпсований токен");
            }
            return json::parse(decodeBase64Url(token.substr(first + 1, last - first - 1)));
        }

        // той самий UUID, який рахує сама гра: MD5 з позначкою версії 3
        Uuid uuidFrom(std::string_view text) {
            Uuid uuid{};
            unsigned int size = 0;
            if (EVP_Digest(text.data(), text.size(), uuid.data(), &size, EVP_md5(), nullptr) != 1) {
                throw std::runtime_error("не вдалося порахувати MD5");
            }
            uuid[6] = static_cast<std::uint8_t>((uuid[6] & 0x0f) | 0x30);
            uuid[8] = static_cast<std::uint8_t>((uuid[8] & 0x3f) | 0x80);
            return uuid;
        }

        std::string readBlock(BinaryReader& r) {
            const auto data = r.bytes(r.le<std::uint32_t>());
            return {data.begin(), data.end()};
        }
    }

    void LoginPacket::read(BinaryReader& r) {
        r.i32_be();  // версія протоколу
        const auto request = r.string();
        BinaryReader inner{{reinterpret_cast<const std::uint8_t*>(request.data()), request.size()}};
        const auto login = json::parse(readBlock(inner));
        // далі йде другий токен, зі скіном: поки не читаємо

        const auto player = tokenData(login.at("Token").get<std::string>());
        auto name = player.at("xname").get<std::string>();
        const auto xuid = player.value("xid", "");  // номер акаунта Xbox; порожній без входу в акаунт

        const bool badName = name.empty() || name.size() > 64
                             || std::ranges::any_of(name, [](unsigned char c) { return c < 32 || c == 127; });
        if (badName) {
            throw std::runtime_error("погане ім'я гравця");
        }
        identity_.uuid = uuidFrom(xuid.empty() ? "offline:" + name : "pocket-auth-1-xuid:" + xuid);
        identity_.name = std::move(name);
    }
}  // namespace gc::protocol