// bench_water: скільки коштує вода, що стоїть, тече й розливається повінню
#include <algorithm>
#include <chrono>
#include <cstddef>
#include <print>
#include <string_view>
#include <vector>

#include "game/World.hpp"
#include "world/block/Blocks.hpp"

using namespace gc;
using Clock = std::chrono::steady_clock;

namespace {
    constexpr int RADIUS = 6;
    constexpr int FROM = -RADIUS * 16;
    constexpr int TO = RADIUS * 16 + 15;
    constexpr int FLOOR = 100;

    game::World flat() {
        game::World world{RADIUS};
        for (int x = FROM; x <= TO; ++x) {
            for (int z = FROM; z <= TO; ++z) {
                world.blocks().setBlock(x, FLOOR, z, world::blocks::STONE.hash);
            }
        }
        world.tick(0.05f);
        return world;
    }

    void report(std::string_view name, game::World& world, int ticks) {
        game::Water water;  // окремо від решти світу, щоб міряти лише воду
        world.blocks().takeChanges();  // підготовку не рахуємо
        std::vector<double> times;
        std::size_t changes = 0;
        for (int i = 0; i < ticks; ++i) {
            const auto start = Clock::now();
            water.tick(world);
            times.push_back(std::chrono::duration<double, std::micro>(Clock::now() - start).count());
            changes += world.blocks().takeChanges().size();
        }
        std::ranges::sort(times);
        double total = 0;
        for (const double time : times) {
            total += time;
        }
        std::println("{:24} p50 {:8.2f} мкс, найдовший {:8.1f} мкс, змін {:7}, на зміну {:6.0f} нс", name,
                     times[times.size() / 2], times.back(), changes,
                     changes ? total * 1000 / static_cast<double>(changes) : 0.);
    }
}  // namespace

int main() {
    {
        auto world = flat();
        for (int x = FROM; x <= TO; ++x) {
            for (int z = FROM; z <= TO; ++z) {
                world.blocks().setBlock(x, FLOOR + 1, z, world::blocks::WATER.hash);
            }
        }
        world.blocks().takeTouched();
        report("озеро стоїть", world, 1000);
    }
    {
        auto world = flat();
        world.blocks().setBlock(8, FLOOR + 1, 8, world::blocks::WATER.hash);
        report("одне джерело", world, 100);
    }
    {
        auto world = flat();
        for (int x = FROM; x <= TO; x += 16) {
            for (int z = FROM; z <= TO; z += 16) {
                world.blocks().setBlock(x + 8, FLOOR + 1, z + 8, world::blocks::WATER.hash);
            }
        }
        report("169 джерел одразу", world, 100);
    }
    {
        auto world = flat();
        for (int x = FROM; x <= TO; x += 3) {
            for (int z = FROM; z <= TO; z += 3) {
                world.blocks().setBlock(x, FLOOR + 20, z, world::blocks::WATER.hash);
            }
        }
        report("повінь: 4900 водоспадів", world, 600);
    }
}
