#pragma once

#include <openssl/evp.h>

#include <memory>
#include <string>
#include <string_view>

namespace goodcore::net {

    // Server operator identity for NetherNet SDP answers (ES384).
    class ServerIdentity {
    public:
        // Loads the key from a PEM file, or generates and saves a new one.
        explicit ServerIdentity(const std::string& key_path);

        // Returns the SDP answer with an a=identity line inserted before m=.
        std::string sign_answer(std::string sdp) const;

    private:
        std::string sign(std::string_view input) const;

        std::unique_ptr<EVP_PKEY, decltype(&EVP_PKEY_free)> key_{nullptr, &EVP_PKEY_free};
    };

}  // namespace goodcore::net