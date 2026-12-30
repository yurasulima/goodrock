// bench_mobs [зомбі]: скільки коштує те, що вміють моби: поява, пошук шляху, погоня, удари, горіння
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <print>
#include <string_view>
#include <utility>
#include <vector>

#include "game/PathFinder.hpp"
#include "game/Spawner.hpp"
#include "game/Spawning.hpp"
#include "game/World.hpp"
#include "world/FlatChunk.hpp"
#include "world/Light.hpp"
#include "world/block/Blocks.hpp"
#include "world/item/Items.hpp"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

using namespace gc;
using Clock = std::chrono::steady_clock;

namespace {
    constexpr int DAY = 1'000;
    constexpr int DUSK = 13'000;  // сонце вже не палить, а нові зомбі ще не з'являються
    constexpr int MIDNIGHT = 18'000;  // з'являються
    constexpr int RADIUS = 8;
    constexpr int FEET = 16;  // рівний світ: трава на 15
    constexpr int WARMUP = 40;
    constexpr int TICKS = 300;
    constexpr entity::Position CENTER{8.5f, FEET, 8.5f};

    // справжні пагорби щоразу інші, щойно зміниться генератор, а рівнина завжди та сама
    class Flat : public world::Generator {
    public:
        world::Chunk generate(int, int) const override {
            return world::makeFlatChunk();
        }
        int surfaceHeight(int, int) const override {
            return FEET - 1;
        }
        core::BlockPos spawn() const override {
            return {8, FEET, 8};
        }
    };

    const world::ChunkSource& flat() {
        static const world::ChunkSource source{nullptr, std::make_shared<Flat>()};
        return source;
    }
    const world::ChunkSource& hills() {
        static const world::ChunkSource source;
        return source;
    }

    float feetAt(const world::ChunkSource& source, float x, float z) {
        const int ground =
                source.generator().surfaceHeight(static_cast<int>(std::floor(x)), static_cast<int>(std::floor(z)));
        return static_cast<float>(ground + 1);
    }

    double millis(Clock::time_point start) {
        return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
    }

    void report(std::string_view name, std::vector<double> times) {
        std::ranges::sort(times);
        std::println("  p50 {:8.4f}  p99 {:8.4f}  max {:8.4f} мс  {}", times[times.size() / 2],
                     times[times.size() * 99 / 100], times.back(), name);
    }

    // Одна дія багато разів, по 10 на замір, бо найшвидші коротші за крок годинника.
    // fn повертає число, щоб компілятор не
    // викинув роботу; його й показуємо
    template <class Fn>
    void measure(std::string_view name, Fn fn) {
        constexpr int SAMPLES = 200;
        constexpr int CALLS = 10;
        std::vector<double> times;
        std::size_t result = 0;
        for (int i = 0; i < SAMPLES; ++i) {
            const auto start = Clock::now();
            for (int j = 0; j < CALLS; ++j) {
                result = fn();
            }
            times.push_back(millis(start) / CALLS);
        }
        std::ranges::sort(times);
        std::println("  p50 {:8.4f}  p99 {:8.4f} мс  {}: {}", times[SAMPLES / 2], times[SAMPLES * 99 / 100], name,
                     result);
    }

    void fill(world::BlockStorage& blocks, core::BlockPos from, core::BlockPos to, std::int32_t block) {
        for (int x = from.x; x <= to.x; ++x) {
            for (int y = from.y; y <= to.y; ++y) {
                for (int z = from.z; z <= to.z; ++z) {
                    blocks.setBlock(x, y, z, block);
                }
            }
        }
    }

    // кам'яна коробка навколо точки, зсередини порожня
    void box(world::BlockStorage& blocks, core::BlockPos center, int radius) {
        const auto stone = world::blocks::STONE.hash;
        const auto [x, y, z] = center;
        fill(blocks, {x - radius, y, z - radius}, {x + radius, y + 3, z + radius}, stone);
        fill(blocks, {x - radius + 1, y, z - radius + 1}, {x + radius - 1, y + 2, z + radius - 1},
             world::blocks::AIR.hash);
    }

    void actions() {
        std::println("Одна дія:");
        const auto stone = world::blocks::STONE.hash;
        const core::BlockPos from{0, FEET, 8};
        const core::BlockPos to{20, FEET, 8};
        const auto path = [&](const world::BlockStorage& blocks) {
            return [&] { return game::findPath(blocks, from, to).size(); };
        };
        world::BlockStorage open{RADIUS, flat()};
        measure("шлях на 20 блоків по рівному, кроків", path(open));

        world::BlockStorage walled{RADIUS, flat()};
        fill(walled, {10, FEET, 2}, {10, FEET + 2, 14}, stone);
        measure("шлях в обхід стіни, кроків", path(walled));

        world::BlockStorage closed{RADIUS, flat()};
        box(closed, to, 3);
        measure("шлях до замкненого гравця, кроків", path(closed));

        measure("підлоги в стовпці, знайдено", [&] { return game::standingSpots(open, 8, 8).size(); });
        const auto sky = [](const world::BlockStorage& blocks, core::BlockPos at) {
            return [&blocks, at] { return static_cast<std::size_t>(world::skyLight(blocks, at)); };
        };
        const auto glow = [](const world::BlockStorage& blocks, core::BlockPos at) {
            return [&blocks, at] { return static_cast<std::size_t>(world::blockLight(blocks, at)); };
        };
        measure("світло неба просто неба", sky(open, from));
        measure("світло неба в закритій кімнаті", sky(closed, to));

        world::BlockStorage hall{RADIUS, flat()};  // темна зала: небо шукаємо на всю відстань, але не знаходимо
        box(hall, {8, FEET, 8}, 20);
        measure("світло неба у великій темній залі", sky(hall, {8, FEET, 8}));
        measure("світло блоків, факелів немає", glow(open, from));
        open.setBlock(from.x + 13, FEET, from.z, open.types().find("minecraft:torch")->hash);
        measure("світло блоків, факел за 13 кроків", glow(open, from));
    }

    struct Scene {
        const world::ChunkSource& source;
        game::World world{RADIUS, source};
        std::vector<entt::entity> players;
        int time = DUSK;

        explicit Scene(const world::ChunkSource& from = flat()) : source{from} {}

        void addPlayer(entity::Position at) {
            players.push_back(world.addPlayer(at));
            world.setPrey(players.back(), true);
        }

        // квадратом навколо гравця, але не ближче за hole блоків до нього
        void addZombies(int count, int hole = 4) {
            for (int radius = hole, left = count; left > 0; ++radius) {
                for (int dx = -radius; dx <= radius && left > 0; ++dx) {
                    for (int dz = -radius; dz <= radius && left > 0; ++dz) {
                        if (std::max(std::abs(dx), std::abs(dz)) == radius) {
                            const float x = CENTER.x + static_cast<float>(dx);
                            const float z = CENTER.z + static_cast<float>(dz);
                            world.commands().push(game::SpawnMob{.position = {x, feetAt(source, x, z), z}});
                            --left;
                        }
                    }
                }
            }
        }

        // те, що в грі щотіка робить Server
        void tick() {
            world.setTime(time);
            world.tick(0.05f);
            world.blocks().takeChanges();
        }

        std::size_t takeHits() {
            return std::exchange(world.playerHits(), {}).size();
        }
        std::size_t takeEvents(game::MobEvent::Kind kind) {
            const auto events = std::exchange(world.mobEvents(), {});
            return static_cast<std::size_t>(std::ranges::count(events, kind, &game::MobEvent::kind));
        }
        template <class Component>
        std::size_t count() const {
            return world.registry().view<const Component>().size();
        }
    };

    // before(номер тіка) у час не входить
    template <class Fn>
    void run(std::string_view name, Scene& scene, Fn before) {
        for (int i = 0; i < WARMUP; ++i) {
            scene.tick();
        }
        scene.takeHits();
        scene.world.mobEvents().clear();
        std::vector<double> times;
        for (int i = 0; i < TICKS; ++i) {
            before(i);
            const auto start = Clock::now();
            scene.tick();
            times.push_back(millis(start));
        }
        report(name, std::move(times));
    }
    void run(std::string_view name, Scene& scene) {
        run(name, scene, [](int) {});
    }

    void scenes(int zombies) {
        std::println("\nТік цілого світу, зомбі: {}", zombies);
        {
            Scene scene;
            scene.addPlayer(CENTER);
            run("нікого, лише гравець", scene);
        }
        {
            Scene scene;
            scene.addZombies(zombies);
            run("блукають, гравців немає", scene);
        }
        for (const auto* source : {&flat(), &hills()}) {
            // гравець бігає по колу, тож шлях весь час інший
            Scene scene{*source};
            scene.addPlayer(CENTER);
            scene.addZombies(zombies);
            run(source == &flat() ? "женуться рівниною" : "женуться пагорбами", scene, [&](int i) {
                const float angle = static_cast<float>(i) * 0.02f;
                const float x = CENTER.x + 12.f * std::cos(angle);
                const float z = CENTER.z + 12.f * std::sin(angle);
                scene.world.setPosition(scene.players[0], {x, feetAt(*source, x, z), z});
            });
            std::println("      женеться: {}", scene.count<entity::Hunting>());
        }
        {
            Scene scene;
            scene.addPlayer(CENTER);
            scene.addZombies(zombies, 1);
            run("збилися навколо гравця й б'ють", scene);
            std::println("      ударів: {}", scene.takeHits());
        }
        {
            // гравця видно, але дійти до нього не можна: кожен пошук витрачає весь бюджет
            Scene scene;
            const auto x = static_cast<int>(CENTER.x);
            const auto z = static_cast<int>(CENTER.z);
            fill(scene.world.blocks(), {x, FEET, z}, {x, FEET + 4, z}, world::blocks::STONE.hash);
            scene.addPlayer({CENTER.x, FEET + 5, CENTER.z});
            scene.addZombies(zombies);
            run("гравець на стовпі, шляху немає", scene);
            std::println("      женеться: {}", scene.count<entity::Hunting>());
        }
        {
            // промінь до кожного з гравців, і жодного не видно
            Scene scene;
            const core::BlockPos home{static_cast<int>(CENTER.x), FEET, static_cast<int>(CENTER.z)};
            box(scene.world.blocks(), home, 3);
            for (int i = 0; i < 10; ++i) {
                scene.addPlayer(CENTER);
            }
            scene.addZombies(zombies, 5);
            run("10 гравців сховалися за стінами", scene);
            std::println("      женеться: {}", scene.count<entity::Hunting>());
        }
        {
            // урон 0: ніхто не гине, а решта як у справжнього удару. Удвічі рідше, ніж дозволяє захист після удару
            Scene scene;
            scene.addPlayer(CENTER);
            scene.addZombies(zombies);
            run("кожного б'ють раз на секунду", scene, [&](int i) {
                int number = 0;
                for (const auto e : scene.world.registry().view<const entity::Mob>()) {
                    if (number++ % 20 == i % 20) {
                        scene.world.commands().push(
                                game::HurtMob{.target = e, .damage = 0, .from = CENTER, .attacker = scene.players[0]});
                    }
                }
            });
            std::println("      ударів: {}", scene.takeEvents(game::MobEvent::Kind::HURT));
        }
        {
            Scene scene;
            scene.time = DAY;
            scene.addZombies(zombies);
            run("горять удень", scene);
            std::println("      горить: {}", scene.count<entity::Burning>());
        }
    }

    // усі гинуть в один тік: лут, а за секунду зникнення
    void massDeath(int zombies) {
        world::items();  // список предметів будується раз, при першому луті; у грі він уже готовий
        std::vector<double> death, vanish;
        for (int round = 0; round < 20; ++round) {
            Scene scene;
            scene.addPlayer(CENTER);
            scene.addZombies(zombies);
            scene.tick();
            for (const auto e : scene.world.registry().view<const entity::Mob>()) {
                scene.world.commands().push(game::HurtMob{
                        .target = e, .damage = game::MOB_HEALTH, .from = CENTER, .attacker = scene.players[0]});
            }
            auto start = Clock::now();
            scene.tick();
            death.push_back(millis(start));
            while (scene.count<entity::Mob>() > 0) {
                start = Clock::now();
                scene.tick();
                if (scene.count<entity::Mob>() == 0) {
                    vanish.push_back(millis(start));
                }
            }
        }
        report("усі гинуть в один тік", std::move(death));
        report("усі зникають в один тік", std::move(vanish));
    }

    // Сам Spawner, без решти світу. Команди викидаємо, тож ліміт мобів не заповнюється і він шукає місця завжди
    void spawner(int players) {
        game::World world{12, hills()};
        for (int i = 0; i < players; ++i) {
            // 7 просте щодо 100, тож сотня гравців розходиться по різних місцях
            const int place = i * 7 % 100;
            const float x = static_cast<float>(place % 10) * 20.f - 90.f;
            const float z = static_cast<float>(place / 10) * 20.f - 90.f;
            world.addPlayer({x, feetAt(hills(), x, z), z});
        }
        world.setTime(MIDNIGHT);
        game::Spawner spawner;
        std::vector<double> times;
        std::size_t spawned = 0;
        for (int i = 0; i < 10'000; ++i) {
            const auto start = Clock::now();
            spawner.tick(world);
            times.push_back(millis(start));
            spawned += world.commands().take().size();
        }
        report(players == 1 ? "1 гравець" : "100 гравців", std::move(times));
        std::println("      з'явилося: {}", spawned);
    }
}  // namespace

int main(int argc, char** argv) {
#ifdef _WIN32
    // щоб інші програми рідше забирали процесор посеред заміру; зовсім заборонити це не можна
    if (!SetPriorityClass(GetCurrentProcess(), HIGH_PRIORITY_CLASS) ||
        !SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST)) {
        std::println("пріоритет підняти не вдалося");
    }
#endif
    // більше не варто: у тисняві кожен зомбі перевіряє всіх сусідів, і час росте як квадрат
    const int zombies = std::clamp(argc > 1 ? std::atoi(argv[1]) : 200, 1, 2'000);
    actions();
    scenes(zombies);
    massDeath(zombies);
    std::println("\nПошук місць для появи опівночі, один тік:");
    spawner(1);
    spawner(100);
}
