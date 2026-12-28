#pragma once

#include <cstdint>

namespace gc::world {
    // Послідовність «випадкових» чисел: той самий початок завжди дає ті самі числа.
    // Своя, бо числа зі std::uniform_int_distribution у різних компіляторів різні
    class Random {
    public:
        explicit Random(std::uint64_t seed) : state_{seed} {}

        // від 0 до 1, без самої одиниці
        float unit() {
            return static_cast<float>(next() >> 40) / 16777216.f;
        }
        float between(float from, float to) {
            return from + unit() * (to - from);
        }

    private:
        // алгоритм splitmix64
        std::uint64_t next() {
            state_ += 0x9e3779b97f4a7c15ull;
            std::uint64_t z = state_;
            z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
            z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
            return z ^ (z >> 31);
        }

        std::uint64_t state_;
    };

    // свій початок послідовності для кожного чанка
    inline std::uint64_t chunkSeed(int cx, int cz, std::uint32_t seed) {
        return static_cast<std::uint64_t>(static_cast<std::uint32_t>(cx)) * 0x9e3779b185ebca87ull ^
               static_cast<std::uint64_t>(static_cast<std::uint32_t>(cz)) * 0xc2b2ae3d27d4eb4full ^ seed;
    }
}  // namespace gc::world