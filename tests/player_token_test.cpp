#include <openssl/bn.h>
#include <openssl/core_names.h>
#include <openssl/ecdsa.h>
#include <openssl/x509.h>

#include <catch2/catch_test_macros.hpp>
#include <nlohmann/json.hpp>

#include "net/MicrosoftKeys.hpp"
#include "net/ServerIdentity.hpp"

using namespace gc;
using nlohmann::json;

namespace {
    constexpr std::int64_t NOW = 1'800'000'000;

    std::string sign(EVP_PKEY* key, const EVP_MD* hash, const std::string& text) {
        auto* ctx = EVP_MD_CTX_new();
        EVP_DigestSignInit(ctx, nullptr, hash, nullptr, key);
        const auto* data = reinterpret_cast<const unsigned char*>(text.data());
        std::size_t size = 0;
        EVP_DigestSign(ctx, nullptr, &size, data, text.size());
        std::string out(size, '\0');
        EVP_DigestSign(ctx, reinterpret_cast<unsigned char*>(out.data()), &size, data, text.size());
        out.resize(size);
        EVP_MD_CTX_free(ctx);
        return out;
    }

    // DER -> два числа по 48 байтів, як у справжнього клієнта
    std::string rawSignature(const std::string& der) {
        const auto* p = reinterpret_cast<const unsigned char*>(der.data());
        auto* sig = d2i_ECDSA_SIG(nullptr, &p, static_cast<long>(der.size()));
        std::string out(96, '\0');
        auto* to = reinterpret_cast<unsigned char*>(out.data());
        BN_bn2binpad(ECDSA_SIG_get0_r(sig), to, 48);
        BN_bn2binpad(ECDSA_SIG_get0_s(sig), to + 48, 48);
        ECDSA_SIG_free(sig);
        return out;
    }

    std::string base64(const std::string& in) {
        std::string out(4 * ((in.size() + 2) / 3) + 1, '\0');
        out.resize(static_cast<std::size_t>(EVP_EncodeBlock(reinterpret_cast<unsigned char*>(out.data()),
                                                            reinterpret_cast<const unsigned char*>(in.data()),
                                                            static_cast<int>(in.size()))));
        return out;
    }

    // граємо і за Microsoft, і за клієнта
    struct Fixture {
        net::PublicKey microsoft{EVP_RSA_gen(2048), &EVP_PKEY_free};
        net::PublicKey client{EVP_EC_gen("P-384"), &EVP_PKEY_free};
        json claims{{"iss", "https://authorization.franchise.minecraft-services.net/"},
                    {"aud", "api://auth-minecraft-services/multiplayer"},
                    {"exp", NOW + 3600},
                    {"xid", "2535411111111111"},
                    {"xname", "Тест"}};
        std::string fingerprint = "a=fingerprint:sha-256 AA:BB:CC\r\n";

        Fixture() {
            unsigned char* der = nullptr;
            const int size = i2d_PUBKEY(client.get(), &der);
            claims["cpk"] = base64({reinterpret_cast<char*>(der), static_cast<std::size_t>(size)});
            OPENSSL_free(der);
        }

        std::string offer() const {
            const auto body = net::base64url(R"({"alg":"RS256","kid":"k1"})") + "." + net::base64url(claims.dump());
            const auto token = body + "." + net::base64url(sign(microsoft.get(), EVP_sha256(), body));
            const auto header = net::base64url(R"({"alg":"ES384"})");
            const auto text = header + "." + net::base64url(net::fingerprintsJson(fingerprint));
            const auto owner = header + ".." + net::base64url(rawSignature(sign(client.get(), EVP_sha384(), text)));
            const json assertion{{"token", token}, {"fingerprints", owner}};
            return "v=0\r\n" + fingerprint + "a=identity:" + base64(json{{"assertion", assertion.dump()}}.dump()) +
                   "\r\nm=application\r\n";
        }

        server::PlayerIdentity verify(const std::string& sdp, std::int64_t now = NOW) const {
            return net::verifyOffer(
                    sdp, [this](const std::string& id) { return id == "k1" ? microsoft : nullptr; }, now);
        }
    };
}  // namespace

TEST_CASE("справжній гравець проходить перевірку") {
    const Fixture f;
    const auto player = f.verify(f.offer());
    CHECK(player.name == "Тест");
    CHECK(player.xuid == "2535411111111111");
    CHECK((player.uuid[6] >> 4) == 3);
}

TEST_CASE("чужий або зіпсований токен не проходить") {
    Fixture f;
    const auto good = f.offer();

    SECTION("підписала не Microsoft") {
        const Fixture other;
        CHECK_THROWS(other.verify(good));
    }
    SECTION("прострочений") {
        CHECK_THROWS(f.verify(good, NOW + 7200));
    }
    SECTION("не для гри") {
        f.claims["aud"] = "щось інше";
        CHECK_THROWS(f.verify(f.offer()));
    }
    SECTION("перехоплений токен з іншим з'єднанням") {
        auto stolen = good;
        stolen.replace(stolen.find("AA:BB"), 5, "11:22");
        CHECK_THROWS(f.verify(stolen));
    }
    SECTION("без входу в акаунт") {
        CHECK_THROWS(f.verify("v=0\r\n" + f.fingerprint));
        f.claims["xid"] = "";
        CHECK_THROWS(f.verify(f.offer()));
    }
}

TEST_CASE("ключі Microsoft читаються зі списку") {
    const Fixture f;
    const auto number = [&](const char* name) {
        BIGNUM* n = nullptr;
        EVP_PKEY_get_bn_param(f.microsoft.get(), name, &n);
        std::string out(static_cast<std::size_t>(BN_num_bytes(n)), '\0');
        BN_bn2bin(n, reinterpret_cast<unsigned char*>(out.data()));
        BN_free(n);
        return net::base64url(out);
    };
    const json list{{"keys", {{{"kty", "RSA"}, {"kid", "k1"}, {"n", number("n")}, {"e", number("e")}}}}};
    const auto keys = net::parseKeys(list.dump());
    REQUIRE(keys.size() == 1);
    CHECK(EVP_PKEY_eq(keys.at("k1").get(), f.microsoft.get()) == 1);
}
