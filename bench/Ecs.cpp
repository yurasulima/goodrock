#include <spdlog/spdlog.h>

#include <algorithm>
#include <chrono>
#include <random>
#include <vector>

#include "entity/Components.hpp"
#include "entity/Movement.hpp"

using namespace gc::entity;

int main() {
    entt::registry registry;
    std::mt19937 random{42};  // той самий seed, щоб запуски були однакові
    std::uniform_real_distribution<float> speed{-4.f, 4.f};

    for (int i = 0; i < 20000; ++i) {
        const auto e = registry.create();
        registry.emplace<Position>(e, 0.f, 16.f, 0.f);
        registry.emplace<Velocity>(e, speed(random), 0.f, speed(random));
    }

    std::vector<double> times;
    for (int t = 0; t < 1000; ++t) {
        const auto start = std::chrono::steady_clock::now();
        move(registry, 0.05f);
        times.push_back(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count());
    }
    std::ranges::sort(times);
    spdlog::info("move: p50={:.4f} p99={:.4f} max={:.4f} мс", times[500], times[990], times.back());
}