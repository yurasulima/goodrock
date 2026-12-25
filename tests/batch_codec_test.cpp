#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <cstdint>
#include <random>
#include <span>
#include <vector>

#include "protocol/BatchCodec.hpp"
#include "protocol/Constants.hpp"
#include "protocol/Types.hpp"

using namespace gc::protocol;

TEST_CASE("BatchCodec decompress uncompressed", "[batch_codec]") {
    std::vector<std::byte> raw = {std::byte{0xff}, std::byte{0x01}, std::byte{0x02}, std::byte{0x03}};
    auto decompressed = decompress(raw);
    REQUIRE(decompressed.has_value());
    REQUIRE(decompressed->size() == 3);
    REQUIRE((*decompressed)[0] == std::byte{0x01});
}

namespace {
    // складає повідомлення назад у батч, як це робить Connection
    std::vector<std::byte> join(const std::vector<std::vector<std::byte>>& messages) {
        std::vector<std::byte> batch;
        for (std::size_t i = 0; i < messages.size(); ++i) {
            CHECK(messages[i].front() == static_cast<std::byte>(messages.size() - 1 - i));  // скільки ще буде
            batch.insert(batch.end(), messages[i].begin() + 1, messages[i].end());
        }
        return batch;
    }
}  // namespace

TEST_CASE("батч читається назад: малий, стиснутий і поділений на частини") {
    std::mt19937 random{1};
    for (const std::size_t size : {0u, 10u, 253u, 254u, 5'000u, 60'000u}) {
        CAPTURE(size);
        std::vector<std::uint8_t> body(size);
        for (auto& byte : body) {
            byte = static_cast<std::uint8_t>(random());  // випадкове майже не стискається
        }
        PacketBatch batch;
        batch.add(9, body);
        batch.add(300, body);  // id на два байти
        CHECK_FALSE(batch.empty());
        const auto messages = batch.take();
        CHECK(batch.empty());
        for (const auto& message : messages) {
            CHECK(message.size() <= MAX_SEGMENT + 1);
        }

        const auto plain = decompress(join(messages));
        REQUIRE(plain);
        BinaryReader reader{{reinterpret_cast<const std::uint8_t*>(plain->data()), plain->size()}};
        for (const std::uint64_t id : {9u, 300u}) {
            BinaryReader packet{reader.bytes(reader.varuint())};
            CHECK(packet.varuint() == id);
            CHECK(std::ranges::equal(packet.bytes(packet.remaining()), body));
        }
        CHECK(reader.remaining() == 0);
    }
}

TEST_CASE("порожній батч нічого не надсилає") {
    CHECK(PacketBatch{}.take().empty());
}

TEST_CASE("зіпсований батч не розпаковується") {
    CHECK_FALSE(decompress({}));
    CHECK_FALSE(decompress(std::vector{std::byte{0x05}, std::byte{0x01}}));  // невідомий спосіб стиснення
    CHECK_FALSE(decompress(std::vector{std::byte{0x00}, std::byte{0xff}, std::byte{0xff}}));
}

TEST_CASE("бомба зі стиснених нулів не розпаковується") {
    PacketBatch batch;
    batch.add(1, std::vector<std::uint8_t>(MAX_BATCH + 1));
    CHECK_FALSE(decompress(join(batch.take())));
}

TEST_CASE("запит налаштувань мережі впізнається за id 193") {
    const std::vector request{std::byte{0x06}, std::byte{0xc1}, std::byte{0x01}};
    CHECK(isNetworkSettingsRequest(request));
    CHECK_FALSE(isNetworkSettingsRequest(std::span{request}.first(2)));
    CHECK_FALSE(isNetworkSettingsRequest(std::vector{std::byte{0x06}, std::byte{0xc2}, std::byte{0x01}}));
}
