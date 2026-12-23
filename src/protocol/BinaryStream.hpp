#pragma once

#include <algorithm>
#include <array>
#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace gc::protocol {

    struct Vec3 {
        float x{}, y{}, z{};
    };

    // UUID bytes in the usual text order (as printed)
    using Uuid = std::array<std::uint8_t, 16>;

    class BinaryWriter {
    public:
        // fixed-size integers, little-endian
        template <std::unsigned_integral T>
        void le(T value) {
            for (std::size_t i = 0; i < sizeof(T); ++i) {
                data_.push_back(static_cast<std::uint8_t>(value >> (8 * i)));
            }
        }
        void u8(std::uint8_t v) {
            le(v);
        }
        void boolean(bool v) {
            u8(v ? 1 : 0);
        }
        void i32(std::int32_t v) {
            le(static_cast<std::uint32_t>(v));
        }
        void i32_be(std::int32_t v) {
            le(std::byteswap(static_cast<std::uint32_t>(v)));
        }
        void f32(float v) {
            le(std::bit_cast<std::uint32_t>(v));
        }

        void varuint(std::uint64_t v) {
            while (v >= 0x80) {
                u8(static_cast<std::uint8_t>(v | 0x80));
                v >>= 7;
            }
            u8(static_cast<std::uint8_t>(v));
        }
        // zigzag: 0, -1, 1, -2 -> 0, 1, 2, 3
        void varint(std::int64_t v) {
            varuint((static_cast<std::uint64_t>(v) << 1) ^ static_cast<std::uint64_t>(v >> 63));
        }

        void bytes(std::span<const std::uint8_t> v) {
            data_.insert(data_.end(), v.begin(), v.end());
        }
        void string(std::string_view v) {
            varuint(v.size());
            data_.insert(data_.end(), v.begin(), v.end());
        }
        // two little-endian u64 halves, so each half is reversed
        void uuid(const Uuid& v) {
            for (int i = 7; i >= 0; --i) {
                u8(v[i]);
            }
            for (int i = 15; i >= 8; --i) {
                u8(v[i]);
            }
        }
        void vec3(const Vec3& v) {
            f32(v.x);
            f32(v.y);
            f32(v.z);
        }
        void blockPos(std::int32_t x, std::int32_t y, std::int32_t z) {
            varint(x);
            varint(y);
            varint(z);
        }
        const std::vector<std::uint8_t>& data() const {
            return data_;
        }

    private:
        std::vector<std::uint8_t> data_;
    };

    // Throws std::out_of_range on truncated or malformed input.
    class BinaryReader {
    public:
        explicit BinaryReader(std::span<const std::uint8_t> data) : data_{data} {}

        std::size_t remaining() const {
            return data_.size();
        }

        std::span<const std::uint8_t> bytes(std::size_t n) {
            if (n > data_.size()) {
                throw std::out_of_range("packet too short");
            }
            const auto out = data_.first(n);
            data_ = data_.subspan(n);
            return out;
        }

        template <std::unsigned_integral T>
        T le() {
            const auto in = bytes(sizeof(T));
            std::uint64_t value = 0;
            for (std::size_t i = 0; i < sizeof(T); ++i) {
                value |= static_cast<std::uint64_t>(in[i]) << (8 * i);
            }
            return static_cast<T>(value);
        }
        std::uint8_t u8() {
            return le<std::uint8_t>();
        }
        bool boolean() {
            return u8() != 0;
        }
        std::int32_t i32() {
            return static_cast<std::int32_t>(le<std::uint32_t>());
        }
        std::int32_t i32_be() {
            return static_cast<std::int32_t>(std::byteswap(le<std::uint32_t>()));
        }
        float f32() {
            return std::bit_cast<float>(le<std::uint32_t>());
        }

        std::uint64_t varuint() {
            std::uint64_t value = 0;
            for (int shift = 0; shift < 64; shift += 7) {
                const auto byte = u8();
                if (shift == 63 && byte > 1) {
                    break;
                }
                value |= static_cast<std::uint64_t>(byte & 0x7f) << shift;
                if ((byte & 0x80) == 0) {
                    return value;
                }
            }
            throw std::out_of_range("varint too long");
        }
        std::int64_t varint() {
            const auto v = varuint();
            return static_cast<std::int64_t>((v >> 1) ^ (~(v & 1) + 1));
        }

        std::string string() {
            const auto n = varuint();
            const auto in = bytes(static_cast<std::size_t>(std::min<std::uint64_t>(n, data_.size() + 1)));
            return {in.begin(), in.end()};
        }
        Uuid uuid() {
            const auto in = bytes(16);
            Uuid out{};
            for (int i = 0; i < 8; ++i) {
                out[i] = in[7 - i];
                out[8 + i] = in[15 - i];
            }
            return out;
        }
        Vec3 vec3() {
            Vec3 v;
            v.x = f32();
            v.y = f32();
            v.z = f32();
            return v;
        }

    private:
        std::span<const std::uint8_t> data_;
    };

}  // namespace gc::protocol
