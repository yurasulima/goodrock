#include "net/ServerIdentity.hpp"

#include <catch2/catch_test_macros.hpp>
#include <filesystem>
#include <string>

using namespace gc::net;

TEST_CASE("ServerIdentity key generation and signing", "[identity]") {
    std::string keyPath = "test_server_key.pem";
    if (std::filesystem::exists(keyPath)) {
        std::filesystem::remove(keyPath);
    }

    {
        ServerIdentity identity(keyPath);
        std::string sdp =
                "v=0\r\no=- 0 0 IN IP4 127.0.0.1\r\ns=-\r\nt=0 0\r\na=fingerprint:sha-256 AA:BB:CC:DD\r\nm=audio 9 "
                "RTP/SAVPF 0\r\n";
        std::string signedSdp = identity.signAnswer(sdp);
        REQUIRE(signedSdp.find("a=identity:") != std::string::npos);
    }

    if (std::filesystem::exists(keyPath)) {
        std::filesystem::remove(keyPath);
    }
}
