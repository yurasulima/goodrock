#include "PlayerToken.hpp"

#include <openssl/ecdsa.h>
#include <openssl/x509.h>

#include <algorithm>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <utility>

#include "ServerIdentity.hpp"

namespace gc::net {
    namespace {
        using nlohmann::json;

        constexpr std::string_view ISSUER = "https://authorization.franchise.minecraft-services.net/";
        constexpr std::string_view AUDIENCE = "api://auth-minecraft-services/multiplayer";
        constexpr std::int64_t CLOCK_ERROR = 60;  // годинники можуть трохи розходитися

        void check(bool ok, const char* what) {
            if (!ok) {
                throw std::runtime_error(what);
            }
        }

        const unsigned char* bytes(std::string_view s) {
            return reinterpret_cast<const unsigned char*>(s.data());
        }

        // токен має вигляд «заголовок.дані.підпис»
        struct Token {
            std::string_view header;
            std::string_view data;
            std::string_view signature;
        };

        Token split(std::string_view token) {
            const auto first = token.find('.');
            const auto last = token.rfind('.');
            check(first != last, "зіпсований токен");
            return {.header = token.substr(0, first),
                    .data = token.substr(first + 1, last - first - 1),
                    .signature = token.substr(last + 1)};
        }

        bool verify(EVP_PKEY* key, const EVP_MD* hash, std::string_view text, std::string_view signature) {
            const std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)> ctx{EVP_MD_CTX_new(), &EVP_MD_CTX_free};
            return ctx && EVP_DigestVerifyInit(ctx.get(), nullptr, hash, nullptr, key) == 1 &&
                   EVP_DigestVerify(ctx.get(), bytes(signature), signature.size(), bytes(text), text.size()) == 1;
        }

        // у токені підпис ES384 — це два числа по 48 байтів, а OpenSSL хоче формат DER
        std::string toDer(std::string_view raw) {
            check(raw.size() == 96, "зіпсований підпис клієнта");
            const std::unique_ptr<ECDSA_SIG, decltype(&ECDSA_SIG_free)> sig{ECDSA_SIG_new(), &ECDSA_SIG_free};
            check(sig != nullptr, "не вистачило пам'яті");
            BIGNUM* r = BN_bin2bn(bytes(raw), 48, nullptr);
            BIGNUM* s = BN_bin2bn(bytes(raw) + 48, 48, nullptr);
            check(ECDSA_SIG_set0(sig.get(), r, s) == 1, "зіпсований підпис клієнта");  // тепер числами володіє sig
            unsigned char* der = nullptr;
            const int size = i2d_ECDSA_SIG(sig.get(), &der);
            check(size > 0, "зіпсований підпис клієнта");
            std::string out(reinterpret_cast<const char*>(der), static_cast<std::size_t>(size));
            OPENSSL_free(der);
            return out;
        }

        // той самий UUID, який рахує сама гра: MD5 з позначкою версії 3
        core::Uuid uuidFrom(std::string_view text) {
            core::Uuid uuid{};
            unsigned int size = 0;
            check(EVP_Digest(text.data(), text.size(), uuid.data(), &size, EVP_md5(), nullptr) == 1,
                  "не вдалося порахувати MD5");
            uuid[6] = static_cast<std::uint8_t>((uuid[6] & 0x0f) | 0x30);
            uuid[8] = static_cast<std::uint8_t>((uuid[8] & 0x3f) | 0x80);
            return uuid;
        }

        // рядок a=identity: base64 від {"assertion":"{\"token\":...,\"fingerprints\":...}", ...}
        json readAssertion(std::string_view sdp) {
            constexpr std::string_view PREFIX = "a=identity:";
            const auto pos = sdp.find(PREFIX);
            check(pos != std::string_view::npos, "гравець не увійшов у Xbox");
            const auto start = pos + PREFIX.size();
            const auto line = sdp.substr(start, sdp.find_first_of("\r\n", start) - start);
            return json::parse(json::parse(decodeBase64(line)).at("assertion").get<std::string>());
        }

        // aud буває і рядком, і списком рядків
        bool isForGame(const json& audience) {
            if (audience.is_string()) {
                return audience.get<std::string>() == AUDIENCE;
            }
            return std::ranges::any_of(audience, [](const json& one) { return one.get<std::string>() == AUDIENCE; });
        }

        // крок 1: токен справді видала Microsoft, він для гри і ще діє
        json verifyToken(std::string_view text, const KeyFinder& findKey, std::int64_t now) {
            const auto token = split(text);
            const auto header = json::parse(decodeBase64(token.header));
            check(header.at("alg").get<std::string>() == "RS256", "невідомий вид підпису");
            const auto key = findKey(header.at("kid").get<std::string>());
            check(key != nullptr, "невідомий ключ Microsoft");
            const auto signedText = text.substr(0, token.header.size() + 1 + token.data.size());
            check(verify(key.get(), EVP_sha256(), signedText, decodeBase64(token.signature)), "підроблений токен");

            auto data = json::parse(decodeBase64(token.data));
            check(data.at("iss").get<std::string>() == ISSUER, "токен видала не Microsoft");
            check(isForGame(data.at("aud")), "токен не для гри");
            check(now < data.at("exp").get<std::int64_t>() + CLOCK_ERROR, "токен прострочений");
            check(now > data.value("nbf", std::int64_t{0}) - CLOCK_ERROR, "токен ще не діє");
            return data;
        }

        // крок 2: з'єднання відкрив саме власник токена, а не той, хто токен перехопив
        void verifyOwner(const std::string& clientKey, std::string_view fingerprints, std::string_view sdp) {
            const auto der = decodeBase64(clientKey);
            const unsigned char* p = bytes(der);
            const PublicKey key{d2i_PUBKEY(nullptr, &p, static_cast<long>(der.size())), &EVP_PKEY_free};
            check(key && EVP_PKEY_is_a(key.get(), "EC") == 1, "зіпсований ключ клієнта");

            const auto token = split(fingerprints);  // дані порожні, їх рахуємо самі
            const auto header = json::parse(decodeBase64(token.header));
            check(header.at("alg").get<std::string>() == "ES384", "невідомий вид підпису клієнта");
            const auto signedText = std::string{token.header} + "." + base64url(fingerprintsJson(sdp));
            check(verify(key.get(), EVP_sha384(), signedText, toDer(decodeBase64(token.signature))),
                  "токен належить не цьому клієнту");
        }
    }  // namespace

    std::string decodeBase64(std::string_view text) {
        while (text.ends_with('=')) {
            text.remove_suffix(1);
        }
        std::string out;
        std::uint32_t buffer = 0;
        int bits = 0;
        for (char c : text) {
            constexpr std::string_view ALPHABET = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
            if (c == '-') {
                c = '+';
            } else if (c == '_') {
                c = '/';
            }
            const auto value = ALPHABET.find(c);
            check(value != std::string_view::npos, "зіпсований base64");
            buffer = (buffer << 6) | static_cast<std::uint32_t>(value);
            bits += 6;
            if (bits >= 8) {
                bits -= 8;
                out.push_back(static_cast<char>((buffer >> bits) & 0xff));
            }
        }
        return out;
    }

    server::PlayerIdentity verifyOffer(std::string_view sdp, const KeyFinder& findKey, std::int64_t now) {
        const auto assertion = readAssertion(sdp);
        const auto player = verifyToken(assertion.at("token").get<std::string>(), findKey, now);
        verifyOwner(player.at("cpk").get<std::string>(), assertion.at("fingerprints").get<std::string>(), sdp);

        auto name = player.at("xname").get<std::string>();
        auto xuid = player.at("xid").get<std::string>();
        check(!xuid.empty(), "гравець не увійшов у Xbox");
        const bool badName = name.empty() || name.size() > 64 ||
                             std::ranges::any_of(name, [](unsigned char c) { return c < 32 || c == 127; });
        check(!badName, "погане ім'я гравця");
        const auto uuid = uuidFrom("pocket-auth-1-xuid:" + xuid);
        return {.name = std::move(name), .xuid = std::move(xuid), .uuid = uuid};
    }
}  // namespace gc::net
