#include "identity.hpp"

#include <openssl/bn.h>
#include <openssl/core_names.h>
#include <openssl/pem.h>

#include <array>
#include <chrono>
#include <format>
#include <stdexcept>

namespace gc::net {
    namespace {

        void check(bool ok, const char* what) {
            if (!ok) {
                throw std::runtime_error(std::string{"identity: "} + what);
            }
        }

        const unsigned char* bytes(std::string_view s) {
            return reinterpret_cast<const unsigned char*>(s.data());
        }

        std::string base64(std::string_view in) {
            std::string out(4 * ((in.size() + 2) / 3) + 1, '\0');
            const int n = EVP_EncodeBlock(reinterpret_cast<unsigned char*>(out.data()), bytes(in),
                                          static_cast<int>(in.size()));
            out.resize(static_cast<std::size_t>(n));
            return out;
        }

        std::string base64url(std::string_view in) {
            auto out = base64(in);
            for (auto& c : out) {
                if (c == '+') {
                    c = '-';
                } else if (c == '/') {
                    c = '_';
                }
            }
            while (!out.empty() && out.back() == '=') {
                out.pop_back();
            }
            return out;
        }

        // P-384 numbers are always 48 bytes, big-endian, zero padded.
        std::string fixed48(const BIGNUM* n) {
            std::string out(48, '\0');
            check(BN_bn2binpad(n, reinterpret_cast<unsigned char*>(out.data()), 48) == 48, "bignum");
            return out;
        }

        std::string coordinate(const EVP_PKEY* key, const char* name) {
            BIGNUM* n = nullptr;
            check(EVP_PKEY_get_bn_param(key, name, &n) == 1, "public key");
            std::unique_ptr<BIGNUM, decltype(&BN_free)> guard{n, &BN_free};
            return base64url(fixed48(n));
        }

        // {"fingerprint":[{"algorithm":"sha-256","digest":"AA:.."}]}
        std::string fingerprintsJson(std::string_view sdp) {
            constexpr std::string_view PREFIX = "a=fingerprint:";
            std::string list;
            for (auto pos = sdp.find(PREFIX); pos != std::string_view::npos; pos = sdp.find(PREFIX, pos + 1)) {
                const auto start = pos + PREFIX.size();
                const auto line = sdp.substr(start, sdp.find_first_of("\r\n", start) - start);
                const auto space = line.find(' ');
                check(space != std::string_view::npos, "bad fingerprint");
                if (!list.empty()) {
                    list += ',';
                }
                list += std::format(R"({{"algorithm":"{}","digest":"{}"}})", line.substr(0, space),
                                    line.substr(space + 1));
            }
            check(!list.empty(), "no fingerprint in SDP");
            return std::format(R"({{"fingerprint":[{}]}})", list);
        }

    }  // namespace

    ServerIdentity::ServerIdentity(const std::string& keyPath) {
        if (BIO* in = BIO_new_file(keyPath.c_str(), "r")) {
            key_.reset(PEM_read_bio_PrivateKey(in, nullptr, nullptr, nullptr));
            BIO_free(in);
            check(key_ != nullptr, "cannot read key file");
            return;
        }
        key_.reset(EVP_EC_gen("P-384"));
        check(key_ != nullptr, "key generation");
        BIO* out = BIO_new_file(keyPath.c_str(), "w");
        check(out != nullptr, "cannot create key file");
        const int ok = PEM_write_bio_PrivateKey(out, key_.get(), nullptr, nullptr, 0, nullptr, nullptr);
        BIO_free(out);
        check(ok == 1, "cannot save key");
    }

    // ES384 in JWS form: raw r || s, not DER.
    std::string ServerIdentity::sign(std::string_view input) const {
        std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)> ctx{EVP_MD_CTX_new(), &EVP_MD_CTX_free};
        check(ctx && EVP_DigestSignInit(ctx.get(), nullptr, EVP_sha384(), nullptr, key_.get()) == 1, "sign init");
        std::array<unsigned char, 128> der{};
        std::size_t len = der.size();
        check(EVP_DigestSign(ctx.get(), der.data(), &len, bytes(input), input.size()) == 1, "sign");

        const unsigned char* p = der.data();
        std::unique_ptr<ECDSA_SIG, decltype(&ECDSA_SIG_free)> sig{d2i_ECDSA_SIG(nullptr, &p, static_cast<long>(len)),
                                                                  &ECDSA_SIG_free};
        check(sig != nullptr, "signature format");
        return fixed48(ECDSA_SIG_get0_r(sig.get())) + fixed48(ECDSA_SIG_get0_s(sig.get()));
    }

    std::string ServerIdentity::signAnswer(std::string sdp) const {
        using namespace std::chrono;
        const auto now = duration_cast<seconds>(system_clock::now().time_since_epoch()).count();
        const auto header = base64url(R"({"alg":"ES384"})");

        const auto claims = std::format(R"({{"cpk":{{"kty":"EC","crv":"P-384","x":"{}","y":"{}"}},"iat":{},"exp":{}}})",
                                        coordinate(key_.get(), OSSL_PKEY_PARAM_EC_PUB_X),
                                        coordinate(key_.get(), OSSL_PKEY_PARAM_EC_PUB_Y), now, now + 86400);

        const auto body = header + "." + base64url(claims);
        const auto token = body + "." + base64url(sign(body));

        // detached JWS: the payload is signed but not included
        const auto input = header + "." + base64url(fingerprintsJson(sdp));
        const auto detached = header + ".." + base64url(sign(input));

        const auto envelope = std::format(R"({{"assertion":"{{\"token\":\"{}\",\"fingerprints\":\"{}\"}}",)"
                                          R"("idp":{{"domain":"goodcore.local","protocol":"default"}}}})",
                                          token, detached);

        const auto media = sdp.find("m=");
        check(media != std::string::npos, "no media section");
        sdp.insert(media, "a=identity:" + base64(envelope) + "\r\n");
        return sdp;
    }

}  // namespace gc::net
