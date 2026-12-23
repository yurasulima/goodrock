#include "BatchCodec.hpp"

#include <libdeflate.h>

#include <memory>

#include "BinaryStream.hpp"
#include "Constants.hpp"

namespace gc::protocol {
    namespace {

        std::vector<std::byte> frame(std::uint32_t id, std::span<const std::uint8_t> body, bool withCompressionByte) {
            BinaryWriter packet;
            packet.varuint(id);
            packet.bytes(body);

            BinaryWriter batch;
            batch.u8(0x00);  // no more fragments
            if (withCompressionByte) {
                batch.u8(0xff);  // not compressed
            }
            batch.varuint(packet.data().size());
            batch.bytes(packet.data());

            const auto bytes = std::as_bytes(std::span{batch.data()});
            return {bytes.begin(), bytes.end()};
        }

    }  // namespace

    std::vector<std::byte> encode(std::uint32_t id, std::span<const std::uint8_t> body) {
        return frame(id, body, true);
    }

    std::vector<std::byte> encodeInitial(std::uint32_t id, std::span<const std::uint8_t> body) {
        return frame(id, body, false);
    }

    // довжина, потім id пакета 193 (c1 01)
    bool isNetworkSettingsRequest(std::span<const std::byte> batch) {
        return batch.size() >= 3 && batch[1] == std::byte{0xc1} && batch[2] == std::byte{0x01};
    }

    std::optional<std::vector<std::byte>> decompress(std::span<const std::byte> batch) {
        if (batch.empty()) {
            return std::nullopt;
        }
        if (batch.front() == std::byte{0xff}) {
            return std::vector(batch.begin() + 1, batch.end());
        }
        if (batch.front() != std::byte{0x00}) {
            return std::nullopt;
        }

        // декомпресор і буфер переживають виклики, щоб не виділяти їх на кожен батч
        thread_local const std::unique_ptr<libdeflate_decompressor, decltype(&libdeflate_free_decompressor)>
                decompressor{libdeflate_alloc_decompressor(), &libdeflate_free_decompressor};
        if (!decompressor) {
            return std::nullopt;
        }
        thread_local std::vector<std::byte> scratch(MAX_BATCH);

        std::size_t size = 0;
        const auto result = libdeflate_deflate_decompress(decompressor.get(), batch.data() + 1, batch.size() - 1,
                                                          scratch.data(), scratch.size(), &size);
        if (result != LIBDEFLATE_SUCCESS) {
            return std::nullopt;
        }
        return std::vector(scratch.begin(), scratch.begin() + static_cast<std::ptrdiff_t>(size));
    }

}  // namespace gc::protocol
