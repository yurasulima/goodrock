// bench_furnaces [печей]: скільки коштує тік печей, холодних і тих, що горять
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <print>
#include <variant>

#include "game/Furnaces.hpp"
#include "world/BlockStorage.hpp"
#include "world/block/Blocks.hpp"
#include "world/item/Items.hpp"

using namespace gc;
using Clock = std::chrono::steady_clock;

namespace {
    // середній час одного виклику в мікросекундах
    template <class Fn>
    double measure(int times, Fn fn) {
        const auto start = Clock::now();
        for (int i = 0; i < times; ++i) {
            fn(i);
        }
        return std::chrono::duration<double, std::micro>(Clock::now() - start).count() / times;
    }
}  // namespace

int main(int argc, char** argv) {
    constexpr int radius = 5;
    constexpr int side = (radius * 2 + 1) * 16;
    const int total = std::clamp(argc > 1 ? std::atoi(argv[1]) : 1000, 1, side * side);
    world::BlockStorage blocks{radius};
    game::Furnaces furnaces;
    const auto block = blocks.types().find("minecraft:furnace")->hash;
    // розкидаємо по всіх чанках: 7919 просте, тож місця не повторюються
    const auto at = [](int i) {
        const int cell = static_cast<int>(i * 7919LL % (side * side));
        return core::BlockPos{cell % side - radius * 16, 100, cell / side - radius * 16};
    };

    for (int i = 0; i < total; ++i) {
        const auto [x, y, z] = at(i);
        blocks.setBlock(x, y, z, block);
    }
    furnaces.tick(blocks);
    std::println("печей: {}", total);
    std::println("тік, усі холодні: {:8.2f} мкс", measure(1000, [&](int) { furnaces.tick(blocks); }));

    for (int i = 0; i < total; ++i) {
        const auto [x, y, z] = at(i);
        auto& furnace = std::get<world::Furnace>(*blocks.editEntity(x, y, z));
        furnace.slots[world::Furnace::INPUT] = {.id = world::itemId("minecraft:sand"), .count = 64};
        furnace.slots[world::Furnace::FUEL] = {.id = world::itemId("minecraft:coal"), .count = 64};
    }
    std::println("розбудити одну:   {:8.2f} мкс", measure(total, [&](int i) { furnaces.wake(at(i)); }));
    std::println("тік розпалювання: {:8.2f} мкс", measure(1, [&](int) { furnaces.tick(blocks); }));
    std::println("тік, усі горять:  {:8.2f} мкс", measure(1000, [&](int) { furnaces.tick(blocks); }));
    std::println("працює зараз: {}", furnaces.awake());
}
