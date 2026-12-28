#pragma once

#include <openssl/evp.h>

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <string_view>

#include "server/PlayerIdentity.hpp"

namespace gc::net {
    using PublicKey = std::shared_ptr<EVP_PKEY>;
    // дає ключ Microsoft за його номером; nullptr, якщо такого немає
    using KeyFinder = std::function<PublicKey(const std::string& keyId)>;

    // приймає і звичайний base64, і варіант для адрес
    std::string decodeBase64(std::string_view text);

    // перевіряє, хто надіслав SDP offer; now у секундах від 1970 року
    // std::exception, якщо гравцю не можна вірити
    server::PlayerIdentity verifyOffer(std::string_view sdp, const KeyFinder& findKey, std::int64_t now);
}  // namespace gc::net
