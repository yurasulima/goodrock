#pragma once

#include <openssl/evp.h>

#include <memory>
#include <string>
#include <string_view>

namespace gc::net {

    std::string base64url(std::string_view in);
    // відбитки ключів DTLS з SDP у тому вигляді, в якому їх підписують
    std::string fingerprintsJson(std::string_view sdp);

    // Server operator identity for NetherNet SDP answers (ES384).
    class ServerIdentity {
    public:
        // Loads the key from a PEM file, or generates and saves a new one.
        explicit ServerIdentity(const std::string& keyPath);

        // Returns the SDP answer with an a=identity line inserted before m=.
        std::string signAnswer(std::string sdp) const;

    private:
        std::string sign(std::string_view input) const;

        std::unique_ptr<EVP_PKEY, decltype(&EVP_PKEY_free)> key_{nullptr, &EVP_PKEY_free};
    };

}  // namespace gc::net
