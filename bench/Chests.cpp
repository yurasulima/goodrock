// bench_chests [скринь у чанку]: скільки коштують скрині
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <print>
#include <variant>

#include "server/ChunkEncoder.hpp"
#include "world/BlockStorage.hpp"
#include "world/ChunkCodec.hpp"
#include "world/block/Blocks.hpp"
#include "world/item/Items.hpp"

using namespace gc;
using Clock = std::chrono::steady_clock;

namespace {
    // середній час одного виклику в наносекундах
    template <class Fn>
    double measure(int times, Fn fn) {
        const auto start = Clock::now();
        for (int i = 0; i < times; ++i) {
            fn(i);
        }
        return std::chrono::duration<double, std::nano>(Clock::now() - start).count() / times;
    }
}  // namespace

int main(int argc, char** argv) {
    const int perChunk = std::clamp(argc > 1 ? std::atoi(argv[1]) : 100, 1, 4096);
    constexpr int radius = 5;
    world::BlockStorage blocks{radius};
    const int side = (radius * 2 + 1) * 16;
    const int chunks = (radius * 2 + 1) * (radius * 2 + 1);
    const int total = perChunk * chunks;
    const auto chest = blocks.types().find("minecraft:chest")->hash;

    struct Pos {
        int x, y, z;
    };
    const auto at = [&](int i) {
        const int cell = i / chunks;
        const int chunk = i % chunks;
        return Pos{(chunk % (radius * 2 + 1) - radius) * 16 + cell % 16, 100 + cell / 256,
                   (chunk / (radius * 2 + 1) - radius) * 16 + cell / 16 % 16};
    };
    std::println("скринь: {}, чанків: {}, сторона {} блоків", total, chunks, side);
    std::println("поставити скриню:        {:8.0f} нс", measure(total, [&](int i) {
                     const auto [x, y, z] = at(i);
                     blocks.setBlock(x, y, z, chest);
                 }));
    std::println("наповнити всі 27 слотів: {:8.0f} нс", measure(total, [&](int i) {
                     const auto [x, y, z] = at(i);
                     for (auto& stack : std::get<world::Container>(*blocks.editEntity(x, y, z)).slots) {
                         stack = {.id = world::itemId("minecraft:stick"), .count = 64};
                     }
                 }));
    long long found = 0;
    std::println("знайти скриню:           {:8.0f} нс", measure(1'000'000, [&](int i) {
                     const auto [x, y, z] = at(static_cast<int>(i * 7919LL % total));
                     found += blocks.entity(x, y, z) != nullptr;
                 }));
    const auto copies = [&] {
        const auto start = Clock::now();
        auto result = blocks.beginSave();
        std::println("копії для збереження:    {:8.0f} нс на чанк (ігровий потік)",
                     std::chrono::duration<double, std::nano>(Clock::now() - start).count() / chunks);
        return result;
    }();
    std::size_t bytes = 0;
    std::println("запакувати чанк:         {:8.0f} нс (фоновий потік)", measure(chunks, [&](int i) {
                     bytes += world::packChunk(copies[static_cast<std::size_t>(i)].chunk).size();
                 }));
    std::println("закодувати для клієнта:  {:8.0f} нс", measure(chunks, [&](int i) {
                     const auto& copy = copies[static_cast<std::size_t>(i)];
                     bytes += server::encodeChunk(copy.chunk, copy.cx, copy.cz).size();
                 }));
    std::println("знайдено {}, байтів {}", found, bytes);
}
