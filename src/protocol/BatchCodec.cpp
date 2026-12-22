#include "BatchCodec.hpp"

#include <libdeflate.h>

#include <memory>
#include <rtc/common.hpp>

#include "BinaryStream.hpp"

namespace gc::protocol {


    std::vector<std::byte> encode(std::uint32_t id, std::span<const std::uint8_t> body) {




        BinaryWriter packet;
        packet.varuint(id);
        packet.bytes(body);

        BinaryWriter batch;
        batch.u8(0x00);  // no more fragments
        batch.u8(0xff);  // not compressed
        batch.varuint(packet.data().size());
        batch.bytes(packet.data());

        const auto* begin = reinterpret_cast<const std::byte*>(batch.data().data());
        return {begin, begin + batch.data().size()};
    }


    // сюди встав decompress з Main.cpp
    std::optional<std::vector<std::byte>> decompress(std::span<const std::byte> batch) {
        constexpr std::size_t limit = 4 * 1024 * 1024;
        if (batch.empty()) return std::nullopt;
        if (batch.front() == std::byte{0xff}) return std::vector(batch.begin() + 1, batch.end());
        if (batch.front() != std::byte{0x00}) return std::nullopt;

        std::unique_ptr<libdeflate_decompressor, decltype(&libdeflate_free_decompressor)> d{
            libdeflate_alloc_decompressor(), &libdeflate_free_decompressor};
        if (!d) return std::nullopt;

        std::vector<std::byte> out(limit);
        std::size_t size = 0;
        const auto result = libdeflate_deflate_decompress(
            d.get(), batch.data() + 1, batch.size() - 1, out.data(), out.size(), &size);
        if (result != LIBDEFLATE_SUCCESS) return std::nullopt;
        out.resize(size);
        return out;
    }
}  // namespace gc::protocol