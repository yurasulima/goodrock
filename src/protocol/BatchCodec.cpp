#include "BatchCodec.hpp"

#include <libdeflate.h>
#include <spdlog/spdlog.h>

#include <algorithm>
#include <memory>
#include <stdexcept>
#include <tracy/Tracy.hpp>
#include <utility>

#include "Constants.hpp"
#include "protocol/Types.hpp"

namespace gc::protocol {
    namespace {

        std::vector<std::byte> deflate(std::span<const std::uint8_t> data) {
            ZoneScoped;
            thread_local const std::unique_ptr<libdeflate_compressor, decltype(&libdeflate_free_compressor)> compressor{
                    libdeflate_alloc_compressor(1), &libdeflate_free_compressor};

            if (!compressor) {
                throw std::runtime_error("не вдалося створити компресор");
            }

            std::vector<std::byte> out(1 + libdeflate_deflate_compress_bound(compressor.get(), data.size()));
            out[0] = std::byte{0x00};
            const auto size = libdeflate_deflate_compress(compressor.get(), data.data(), data.size(), out.data() + 1,
                                                          out.size() - 1);

            if (size == 0) {
                throw std::runtime_error("не вдалося стиснути батч");
            }
            out.resize(1 + size);
            return out;
        }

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

    void PacketBatch::add(std::uint32_t id, std::span<const std::uint8_t> body) {
        const std::size_t idSize = id < 0x80 ? 1 : 2;  // id пакета менший за 1024
        packets_.varuint(idSize + body.size());
        packets_.varuint(id);
        packets_.bytes(body);
    }

    std::vector<std::vector<std::byte>> PacketBatch::take() {
        ZoneScoped;
        if (packets_.data().empty()) {
            return {};  // у цьому тіку нічого не було
        }

        const auto packets = std::exchange(packets_, {});
        std::vector<std::byte> bytes;
        if (packets.data().size() >= COMPRESSION_THRESHOLD) {
            bytes = deflate(packets.data());
        } else {
            bytes.push_back(std::byte{0xff});  // без стиснення, якщо батч і так маленький
            const auto raw = std::as_bytes(std::span{packets.data()});
            bytes.insert(bytes.end(), raw.begin(), raw.end());
        }

        const auto count = (bytes.size() + MAX_SEGMENT - 1) / MAX_SEGMENT;
        std::vector<std::vector<std::byte>> messages;
        for (std::size_t i = 0; i < count; ++i) {
            const auto offset = i * MAX_SEGMENT;
            const auto part = std::span{bytes}.subspan(offset, std::min(MAX_SEGMENT, bytes.size() - offset));

            auto& message = messages.emplace_back();
            message.push_back(static_cast<std::byte>(count - 1 - i));  // скільки ще буде
            message.insert(message.end(), part.begin(), part.end());
        }
        return messages;
    }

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
