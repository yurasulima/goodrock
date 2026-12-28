#include <spdlog/spdlog.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

#include "game/PlayerData.hpp"
#include "protocol/BatchCodec.hpp"
#include "protocol/Constants.hpp"
#include "protocol/packets/InputActions.hpp"
#include "server/Server.hpp"
#include "storage/MemoryStore.hpp"
#include "world/gen/HillsGenerator.hpp"

using namespace gc;
using protocol::BlockAction;
using protocol::PacketId;

namespace {
    constexpr int DIG_TICKS = 18;  // трава, найдовше з того, що тут копають
    constexpr int BLOCKS = 18;     // два шари довкола ніг

    std::atomic<std::size_t> sentBytes = 0;

    // батч у тому вигляді, в якому його отримує Session
    std::vector<std::byte> batch(PacketId id, const protocol::BinaryWriter& body = {}) {
        auto out = protocol::encode(std::to_underlying(id), body.data());
        out.erase(out.begin());  // байт фрагмента прибирає Connection
        return out;
    }

    struct Player {
        std::shared_ptr<server::Session> session = std::make_shared<server::Session>();
        int x = 0, y = 0, z = 0;  // блок під ногами
        int dug = 0;              // скільки блоків уже викопано

        // клієнт надсилає такий пакет щотіку, навіть коли стоїть
        void input(const std::vector<BlockAction>& actions = {}) {
            protocol::BinaryWriter w;
            w.f32(0.f);
            w.f32(0.f);
            const int ground = y - dug / 9;  // викопав шар: опустився
            w.vec3({static_cast<float>(x) + 0.5f, static_cast<float>(ground) + 1.f + protocol::EYE_HEIGHT,
                    static_cast<float>(z) + 0.5f});
            w.f32(0.f);
            w.f32(0.f);
            w.f32(0.f);
            w.varuint(0);  // прапорці
            w.varuint(1);
            w.varuint(0);
            w.varint(2);
            w.f32(0.f);
            w.f32(0.f);
            w.varuint(0);
            w.vec3({0.f, 0.f, 0.f});
            w.boolean(false);
            w.boolean(false);
            w.boolean(!actions.empty());
            if (!actions.empty()) {
                w.varuint(actions.size());
                for (const auto& a : actions) {
                    w.varint(a.action);
                    w.blockPos(a.x, a.y, a.z);
                    w.varint(a.face);
                }
            }
            session->push(batch(PacketId::PLAYER_AUTH_INPUT, w));
        }

        // дев'ять блоків довкола ніг, потім шар нижче
        BlockAction target(int action, int n) const {
            return {.action = action, .x = x + n % 3 - 1, .y = y - n / 9, .z = z + n / 3 % 3 - 1, .face = 1};
        }

        // ставить блок зі слота 0 на верх указаного
        void place(int px, int py, int pz) {
            protocol::BinaryWriter w;
            w.varint(0);
            w.boolean(false);
            w.varuint(2);  // клік предметом
            w.varuint(0);
            w.varint(0);  // по блоку
            w.u8(0);
            w.blockPos(px, py, pz);
            w.u8(1);      // верхня грань
            w.varint(0);  // слот
            session->push(batch(PacketId::INVENTORY_TRANSACTION, w));
        }
    };

    // prepare готує пакети клієнтів, у час тіку це не входить
    void measure(server::Server& server, std::string_view name, int ticks, const std::function<void(int)>& prepare) {
        sentBytes = 0;
        std::vector<double> times;
        for (int i = 0; i < ticks; ++i) {
            prepare(i);
            const auto start = std::chrono::steady_clock::now();
            server.tick();
            times.push_back(
                    std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count());
        }
        std::ranges::sort(times);
        spdlog::error("  {}: p50={:.2f} p99={:.2f} max={:.2f} мс, {} КБ за тік", name, times[times.size() / 2],
                      times[times.size() * 99 / 100], times.back(), sentBytes.load() / ticks / 1024);
    }

    void run(int count, int spacing) {
        const int side = static_cast<int>(std::ceil(std::sqrt(count)));
        std::vector<Player> players(count);
        std::vector<storage::Record> records;
        for (int i = 0; i < count; ++i) {
            auto& p = players[i];
            p.x = 8 + (i % side - side / 2) * spacing;
            p.z = 8 + (i / side - side / 2) * spacing;
            p.y = world::HillsGenerator{}.surfaceHeight(p.x, p.z);

            game::PlayerData data;
            data.mode = game::GameMode::SURVIVAL;
            data.position = {static_cast<float>(p.x) + 0.5f, static_cast<float>(p.y) + 1.f,
                             static_cast<float>(p.z) + 0.5f};
            data.inventory.put(0, 3, 64);  // земля, щоб було що ставити
            records.push_back({game::playerKey(std::to_string(i)), game::packPlayer(data)});
        }
        const auto store = std::make_shared<storage::MemoryStore>();
        store->put(records);

        server::Server server{store};  // start() не викликаємо: тікаємо самі
        protocol::BinaryWriter packs, radius;
        packs.varuint(3);  // COMPLETED
        radius.varint(4);
        radius.u8(4);
        for (int i = 0; i < count; ++i) {
            const auto& session = players[i].session;
            session->setIdentity({.name = std::to_string(i), .xuid = std::to_string(i), .uuid = {}});
            session->setSender([](const std::vector<std::byte>& data) { sentBytes += data.size(); });
            session->push(batch(PacketId::LOGIN));
            session->push(batch(PacketId::RESOURCE_PACK_CLIENT_RESPONSE, packs));
            session->push(batch(PacketId::REQUEST_CHUNK_RADIUS, radius));
            server.addSession(session);
        }
        const auto waits = [](const Player& p) { return p.session->waitsForChunks(); };
        do {
            server.tick();
            std::this_thread::sleep_for(std::chrono::milliseconds(1));  // чанки готує фоновий потік
        } while (std::ranges::any_of(players, waits));
        for (auto& p : players) {
            p.session->push(batch(PacketId::SET_LOCAL_PLAYER_AS_INITIALIZED));
        }
        const auto stand = [&](int) {
            for (auto& p : players) {
                p.input();
            }
        };
        for (int i = 0; i < 40; ++i) {
            stand(i);
            server.tick();
        }

        spdlog::error("гравців {}, між сусідами {} блоків", count, spacing);
        measure(server, "стоять               ", 100, stand);

        measure(server, "усі ставлять блоки   ", 100, [&](int tick) {
            stand(tick);
            constexpr std::pair<int, int> AROUND[]{{-1, -1}, {0, -1}, {1, -1}, {-1, 0},
                                                   {1, 0},   {-1, 1}, {0, 1},  {1, 1}};
            const int n = tick / 4;  // п'ять блоків за секунду
            for (int i = 0; i < count; ++i) {
                if ((tick + i) % 4 == 0 && n < 24) {
                    auto& p = players[i];
                    const auto [dx, dz] = AROUND[n % 8];
                    p.place(p.x + dx, p.y + n / 8, p.z + dz);
                }
            }
        });

        measure(server, "усі копають          ", (BLOCKS + 1) * DIG_TICKS, [&](int tick) {
            for (int i = 0; i < count; ++i) {
                auto& p = players[i];
                const int own = tick - i % DIG_TICKS;  // щоб не всі докопували в той самий тік
                if (own < 0 || own % DIG_TICKS != 0 || p.dug == BLOCKS) {
                    p.input();
                } else if (own == 0) {
                    p.input({p.target(BlockAction::START, 0)});
                } else {
                    std::vector<BlockAction> actions{p.target(BlockAction::DESTROY, p.dug++)};
                    if (p.dug < BLOCKS) {
                        actions.push_back(p.target(BlockAction::CONTINUE, p.dug));  // одразу береться за наступний
                    }
                    p.input(actions);
                }
            }
        });

        measure(server, "стоять після копання ", 100, stand);

        measure(server, "один засипає копанням", 100, [&](int tick) {
            stand(tick);
            std::vector<BlockAction> actions;
            for (int i = 0; i < 64; ++i) {
                actions.push_back(
                        players[0].target(BlockAction::START, BLOCKS + i % 2));  // щоразу «починає» інший блок
            }
            players[0].input(actions);
        });

        measure(server, "один засипає кліками ", 100, [&](int tick) {
            stand(tick);
            for (int i = 0; i < 64; ++i) {
                players[0].place(players[0].x, players[0].y - 5, players[0].z);  // зайнято: сервер щоразу відмовляє
            }
        });
    }
}  // namespace

// bench_dig [гравців]
int main(int argc, char** argv) {
    spdlog::set_level(spdlog::level::err);  // без рядків про повільні тіки
    spdlog::set_pattern("%v");

    const int players = argc > 1 ? std::clamp(std::atoi(argv[1]), 1, 1000) : 100;
    run(players, 3);    // усі поруч
    run(players, 200);  // кожен у своєму кутку світу
}
