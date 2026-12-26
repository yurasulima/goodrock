#pragma once

#include <array>
#include <cstdint>
#include <vector>

namespace gc::world {
    // java.util.Random: ті самі числа, що й у Java
    class JavaRandom {
    public:
        explicit JavaRandom(std::uint64_t seed) : state_{(seed ^ MULTIPLIER) & MASK} {}

        int nextInt(int bound);  // від 0 до bound - 1
        double nextDouble();     // від 0 до 1
        void skip(int count);    // пропустити стільки чисел

    private:
        static constexpr std::uint64_t MULTIPLIER = 0x5deece66d;
        static constexpr std::uint64_t MASK = (1ull << 48) - 1;

        int next(int bits);

        std::uint64_t state_;
    };

    // Шум Перліна: плавна випадкова функція від трьох координат, приблизно від -1 до 1
    class PerlinNoise {
    public:
        explicit PerlinNoise(JavaRandom& random);

        // yStep: сходинка, до якої округляється висота всередині клітинки; 0: не округляти
        double at(double x, double y, double z, double yStep = 0, double yLimit = 0) const;
        // те саме на рівні y = 0 самої сітки шуму
        double flatAt(double x, double z) const;

    private:
        double sample(double x, double y, double z, double yStep, double yLimit) const;
        int hash(int index) const {
            return table_[index & 255];
        }

        double offsetX_, offsetY_, offsetZ_;
        std::array<std::uint8_t, 256> table_;
    };

    // Двовимірний симплекс-шум: ним змінюється товщина ґрунту
    class SimplexNoise {
    public:
        explicit SimplexNoise(JavaRandom& random);

        double at(double x, double y) const;  // зі зсувом, своїм для кожного шуму

    private:
        double offsetX_, offsetY_;
        std::array<std::uint8_t, 256> table_;
    };

    // Кілька шумів різного масштабу; перший найдрібніший, кожен наступний удвічі більший
    template <class Noise>
    std::vector<Noise> makeOctaves(JavaRandom& random, int count) {
        std::vector<Noise> octaves;
        octaves.reserve(static_cast<std::size_t>(count));
        for (int i = 0; i < count; ++i) {
            octaves.emplace_back(random);
        }
        return octaves;
    }
}  // namespace gc::world
