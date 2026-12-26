#include "Noise.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <utility>

namespace gc::world {
    namespace {
        struct Direction {
            double x, y, z;
        };
        // дванадцять ребер куба, останні чотири повторюються
        constexpr std::array<Direction, 16> DIRECTIONS{{{1, 1, 0},
                                                        {-1, 1, 0},
                                                        {1, -1, 0},
                                                        {-1, -1, 0},
                                                        {1, 0, 1},
                                                        {-1, 0, 1},
                                                        {1, 0, -1},
                                                        {-1, 0, -1},
                                                        {0, 1, 1},
                                                        {0, -1, 1},
                                                        {0, 1, -1},
                                                        {0, -1, -1},
                                                        {1, 1, 0},
                                                        {0, -1, 1},
                                                        {-1, 1, 0},
                                                        {0, -1, -1}}};

        double smooth(double t) {
            return t * t * t * (t * (t * 6. - 15.) + 10.);
        }

        double mix(double t, double from, double to) {
            return from + t * (to - from);
        }

        std::array<std::uint8_t, 256> shuffledTable(JavaRandom& random) {
            std::array<std::uint8_t, 256> table;
            std::iota(table.begin(), table.end(), std::uint8_t{0});
            for (int i = 0; i < 256; ++i) {
                std::swap(table[i], table[i + random.nextInt(256 - i)]);
            }
            return table;
        }
    }  // namespace

    int JavaRandom::next(int bits) {
        state_ = (state_ * MULTIPLIER + 0xb) & MASK;
        return static_cast<int>(static_cast<std::uint32_t>(state_ >> (48 - bits)));
    }

    int JavaRandom::nextInt(int bound) {
        if ((bound & (bound - 1)) == 0) {
            return static_cast<int>(static_cast<std::int64_t>(bound) * next(31) >> 31);
        }
        // хвіст, який не ділиться порівну, відкидаємо, інакше малі числа траплялися б частіше
        while (true) {
            const int bits = next(31);
            const int value = bits % bound;
            if (static_cast<std::int64_t>(bits) - value + (bound - 1) <= 0x7fffffff) {
                return value;
            }
        }
    }

    double JavaRandom::nextDouble() {
        const auto high = static_cast<std::int64_t>(next(26)) << 27;
        return static_cast<double>(high + next(27)) / static_cast<double>(1ll << 53);
    }

    void JavaRandom::skip(int count) {
        for (int i = 0; i < count; ++i) {
            next(32);
        }
    }

    PerlinNoise::PerlinNoise(JavaRandom& random)
        : offsetX_{random.nextDouble() * 256.},
          offsetY_{random.nextDouble() * 256.},
          offsetZ_{random.nextDouble() * 256.},
          table_{shuffledTable(random)} {}

    double PerlinNoise::at(double x, double y, double z, double yStep, double yLimit) const {
        return sample(x + offsetX_, y + offsetY_, z + offsetZ_, yStep, yLimit);
    }

    double PerlinNoise::flatAt(double x, double z) const {
        return sample(x + offsetX_, 0., z + offsetZ_, 0., 0.);
    }

    double PerlinNoise::sample(double x, double y, double z, double yStep, double yLimit) const {
        const double floorX = std::floor(x);
        const double floorY = std::floor(y);
        const double floorZ = std::floor(z);
        x -= floorX;
        y -= floorY;
        z -= floorZ;
        const double tx = smooth(x);
        const double ty = smooth(y);
        const double tz = smooth(z);
        if (yStep != 0.) {
            y -= std::floor(std::min(yLimit, y) / yStep) * yStep;
        }

        const int cellX = static_cast<int>(floorX);
        const int cellY = static_cast<int>(floorY);
        const int cellZ = static_cast<int>(floorZ);
        // внесок одного з восьми кутів клітинки
        const auto corner = [&](int dx, int dy, int dz) {
            const auto& way = DIRECTIONS[hash(hash(hash(cellX + dx) + cellY + dy) + cellZ + dz) & 15];
            return way.x * (x - dx) + way.y * (y - dy) + way.z * (z - dz);
        };
        const auto edge = [&](int dy, int dz) { return mix(tx, corner(0, dy, dz), corner(1, dy, dz)); };
        return mix(tz, mix(ty, edge(0, 0), edge(1, 0)), mix(ty, edge(0, 1), edge(1, 1)));
    }

    SimplexNoise::SimplexNoise(JavaRandom& random)
        : offsetX_{random.nextDouble() * 256.}, offsetY_{random.nextDouble() * 256.}, table_{} {
        random.nextDouble();  // третій зсув двовимірному шуму не потрібен
        table_ = shuffledTable(random);
    }

    double SimplexNoise::at(double x, double y) const {
        static const double SKEW = 0.5 * (std::sqrt(3.) - 1.);
        static const double UNSKEW = (3. - std::sqrt(3.)) / 6.;
        x += offsetX_;
        y += offsetY_;

        const int cellX = static_cast<int>(std::floor(x + (x + y) * SKEW));
        const int cellY = static_cast<int>(std::floor(y + (x + y) * SKEW));
        const double back = (cellX + cellY) * UNSKEW;
        const double x0 = x - (cellX - back);
        const double y0 = y - (cellY - back);
        const int stepX = x0 > y0 ? 1 : 0;
        const int stepY = 1 - stepX;

        const auto corner = [&](int dx, int dy, double cx, double cy) {
            const int inner = table_[(cellY + dy) & 255];
            const auto& way = DIRECTIONS[table_[(cellX + dx + inner) & 255] % 12];
            const double t = 0.5 - cx * cx - cy * cy;
            return t < 0. ? 0. : t * t * t * t * (way.x * cx + way.y * cy);
        };
        return 70. * (corner(0, 0, x0, y0) + corner(stepX, stepY, x0 - stepX + UNSKEW, y0 - stepY + UNSKEW) +
                      corner(1, 1, x0 - 1. + 2. * UNSKEW, y0 - 1. + 2. * UNSKEW));
    }
}  // namespace gc::world
