#include <spdlog/spdlog.h>

#include <algorithm>
#include <chrono>
#include <vector>

#include "entity/Movement.hpp"
#include "entity/Wander.hpp"

using namespace gc::entity;

int main() {
    const gc::world::BlockStorage blocks{4};
    entt::registry registry;
    spawnMobs(registry, 2000);

    std::vector<double> times;
    for (int t = 0; t < 1000; ++t) {
        const auto start = std::chrono::steady_clock::now();
        wander(registry, 0.05f);
        move(registry, blocks, 0.05f);
        times.push_back(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count());
    }
    std::ranges::sort(times);
    spdlog::info("wander+move: p50={:.4f} p99={:.4f} max={:.4f} мс", times[500], times[990], times.back());
}
