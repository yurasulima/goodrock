#include <catch2/catch_test_macros.hpp>

#include <string>

#include "protocol/packets/LoginPacket.hpp"

using namespace gc::protocol;

namespace {
    std::vector<std::uint8_t> loginBytes(const std::string& token) {
        const std::string text = R"({"AuthenticationType":0,"Token":")" + token + R"("})";
        BinaryWriter request;
        request.le(static_cast<std::uint32_t>(text.size()));
        request.bytes({reinterpret_cast<const std::uint8_t*>(text.data()), text.size()});
        request.le(std::uint32_t{0});  // другий токен порожній

        BinaryWriter w;
        w.i32_be(2225);
        w.varuint(request.data().size());
        w.bytes(request.data());
        return w.data();
    }
}

TEST_CASE("ім'я та номер гравця читаються з токена") {
    // {"xname":"Steve","xid":"2535411234567890"}
    const auto bytes = loginBytes("e30.eyJ4bmFtZSI6IlN0ZXZlIiwieGlkIjoiMjUzNTQxMTIzNDU2Nzg5MCJ9.sign");
    BinaryReader reader{bytes};
    LoginPacket login;
    login.read(reader);
    CHECK(login.identity().name == "Steve");
    CHECK(login.identity().uuid[0] == 0x8e);
    CHECK(login.identity().uuid[15] == 0xfe);
}

TEST_CASE("зіпсований токен не проходить") {
    const auto bytes = loginBytes("e30.e30.sign");  // порожні дані, імені немає
    BinaryReader reader{bytes};
    LoginPacket login;
    CHECK_THROWS(login.read(reader));
    CHECK(login.identity().name.empty());
}