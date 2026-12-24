#include "MicrosoftKeys.hpp"

#include <httplib.h>
#include <openssl/core_names.h>
#include <openssl/param_build.h>
#include <spdlog/spdlog.h>

#include <memory>
#include <nlohmann/json.hpp>
#include <stdexcept>

namespace gc::net {
    namespace {
        constexpr auto HOST = "https://authorization.franchise.minecraft-services.net";
        constexpr auto PATH = "/.well-known/keys";
        constexpr std::chrono::seconds TIMEOUT{5};
        constexpr std::chrono::seconds MIN_PAUSE{30};  // щоб вигаданими номерами не змусили качати без кінця

        // ключ RSA — це два великі числа, n та e
        PublicKey makeKey(const std::string& n, const std::string& e) {
            using Number = std::unique_ptr<BIGNUM, decltype(&BN_free)>;
            const auto number = [](const std::string& s) {
                return Number{BN_bin2bn(reinterpret_cast<const unsigned char*>(s.data()), static_cast<int>(s.size()),
                                        nullptr),
                              &BN_free};
            };
            const auto bigN = number(n);
            const auto bigE = number(e);
            const std::unique_ptr<OSSL_PARAM_BLD, decltype(&OSSL_PARAM_BLD_free)> builder{OSSL_PARAM_BLD_new(),
                                                                                           &OSSL_PARAM_BLD_free};
            OSSL_PARAM_BLD_push_BN(builder.get(), OSSL_PKEY_PARAM_RSA_N, bigN.get());
            OSSL_PARAM_BLD_push_BN(builder.get(), OSSL_PKEY_PARAM_RSA_E, bigE.get());
            const std::unique_ptr<OSSL_PARAM, decltype(&OSSL_PARAM_free)> params{OSSL_PARAM_BLD_to_param(builder.get()),
                                                                                  &OSSL_PARAM_free};
            const std::unique_ptr<EVP_PKEY_CTX, decltype(&EVP_PKEY_CTX_free)> ctx{
                    EVP_PKEY_CTX_new_from_name(nullptr, "RSA", nullptr), &EVP_PKEY_CTX_free};
            EVP_PKEY* key = nullptr;
            if (EVP_PKEY_fromdata_init(ctx.get()) != 1
                || EVP_PKEY_fromdata(ctx.get(), &key, EVP_PKEY_PUBLIC_KEY, params.get()) != 1) {
                throw std::runtime_error("зіпсований ключ Microsoft");
            }
            return {key, &EVP_PKEY_free};
        }

        KeyMap download() {
            httplib::Client client{HOST};
            client.set_connection_timeout(TIMEOUT);
            client.set_read_timeout(TIMEOUT);
            const auto response = client.Get(PATH);
            if (!response) {
                throw std::runtime_error(httplib::to_string(response.error()));
            }
            if (response->status != 200) {
                throw std::runtime_error("HTTP " + std::to_string(response->status));
            }
            return parseKeys(response->body);
        }
    }  // namespace

    KeyMap parseKeys(std::string_view text) {
        KeyMap keys;
        const auto list = nlohmann::json::parse(text);
        for (const auto& key : list.at("keys")) {
            if (key.value("kty", "") == "RSA") {
                keys[key.at("kid").get<std::string>()] = makeKey(decodeBase64(key.at("n").get<std::string>()),
                                                                 decodeBase64(key.at("e").get<std::string>()));
            }
        }
        return keys;
    }

    PublicKey MicrosoftKeys::find(const std::string& keyId) {
        std::lock_guard lock{mutex_};
        if (const auto it = keys_.find(keyId); it != keys_.end()) {
            return it->second;
        }
        const auto now = std::chrono::steady_clock::now();
        if (lastDownload_ && now - *lastDownload_ < MIN_PAUSE) {
            return nullptr;
        }
        lastDownload_ = now;
        try {
            keys_ = download();
            spdlog::info("ключі Microsoft: {} шт.", keys_.size());
        } catch (const std::exception& e) {
            spdlog::error("не вдалося завантажити ключі Microsoft: {}", e.what());
        }
        const auto it = keys_.find(keyId);
        return it != keys_.end() ? it->second : nullptr;
    }
}  // namespace gc::net
