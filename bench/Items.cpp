#include "world/item/Items.hpp"

#include <spdlog/spdlog.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

#include "protocol/BatchCodec.hpp"
#include "protocol/Types.hpp"
#include "server/Server.hpp"

using namespace gc;
using protocol::PacketId;

namespace {
    std::atomic<std::size_t> sentBytes = 0;

    // батч у тому вигляді, в якому його отримує Session
    std::vector<std::byte> batch(PacketId id, const protocol::BinaryWriter& body = {}) {
        auto out = protocol::encode(std::to_underlying(id), body.data());
        out.erase(out.begin());  // байт фрагмента прибирає Connection
        return out;
    }

    // гравець, який уже в грі й дивиться у свій бік
    std::shared_ptr<server::Session> join(server::Server& server, float yaw) {
        protocol::BinaryWriter packs, radius, input;
        packs.varuint(3);  // COMPLETED
        radius.varint(4);
        radius.u8(4);
        input.f32(0.f);
        input.f32(yaw);
        input.vec3({8.f, 19.62f, 8.f});
        input.f32(0.f);
        input.f32(0.f);
        input.f32(yaw);

        auto session = std::make_shared<server::Session>();
        session->setSender([](const std::vector<std::byte>& data) { sentBytes += data.size(); });
        session->push(batch(PacketId::LOGIN));
        session->push(batch(PacketId::RESOURCE_PACK_CLIENT_RESPONSE, packs));
        session->push(batch(PacketId::REQUEST_CHUNK_RADIUS, radius));
        server.addSession(session);
        do {
            server.tick();
            std::this_thread::sleep_for(std::chrono::milliseconds(1));  // чанки готує фоновий потік
        } while (session->waitsForChunks());
        session->push(batch(PacketId::SET_LOCAL_PLAYER_AS_INITIALIZED));
        session->push(batch(PacketId::PLAYER_AUTH_INPUT, input));
        server.tick();
        return session;
    }

    // count разів: взяти стак із креативного меню й викинути з нього stack штук, усе одним пакетом
    std::vector<std::byte> throwItems(int count, int stack) {
        protocol::BinaryWriter w;
        w.varuint(static_cast<std::uint64_t>(count));
        for (int i = 0; i < count; ++i) {
            w.varint(-1 - 2 * i);  // номер запиту
            w.varuint(2);          // дві дії
            w.varuint(12);         // взяти з меню
            w.u8(12);
            w.varuint(1 + i % world::items().all().size());
            w.u8(1);
            w.varuint(3);  // викинути
            w.u8(3);
            w.u8(static_cast<std::uint8_t>(stack));
            w.u8(60);  // контейнер: щойно взяте
            w.boolean(false);
            w.u8(50);
            w.i32(-1);
            w.boolean(false);
            w.varuint(0);  // без рядків
            w.i32(0);
        }
        return batch(PacketId::ITEM_STACK_REQUEST, w);
    }

    void measure(server::Server& server, std::string_view name, int ticks) {
        sentBytes = 0;
        std::vector<double> times;
        for (int i = 0; i < ticks; ++i) {
            const auto start = std::chrono::steady_clock::now();
            server.tick();
            times.push_back(
                    std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count());
        }
        if (ticks == 1) {
            spdlog::error("{}: {:.3f} мс, {} КБ", name, times[0], sentBytes.load() / 1024);
            return;
        }
        std::ranges::sort(times);
        spdlog::error("{}: p50={:.3f} p99={:.3f} max={:.3f} мс, {} КБ за тік", name, times[times.size() / 2],
                      times[times.size() * 99 / 100], times.back(), sentBytes.load() / ticks / 1024);
    }
}  // namespace

// bench_items [предметів] [гравців] [штук у кожному]
int main(int argc, char** argv) {
    spdlog::set_level(spdlog::level::err);  // без рядків про повільні тіки
    spdlog::set_pattern("%v");

    const int items = argc > 1 ? std::max(std::atoi(argv[1]), 1) : 10000;
    const int players = argc > 2 ? std::max(std::atoi(argv[2]), 1) : 5;

    const int stack = argc > 3 ? std::clamp(std::atoi(argv[3]), 1, 64) : 1;

    server::Server server;  // start() не викликаємо: тікаємо самі
    std::vector<std::shared_ptr<server::Session>> sessions;
    for (int i = 0; i < players; ++i) {
        sessions.push_back(join(server, 360.f * static_cast<float>(i) / static_cast<float>(players)));
    }
    spdlog::error("предметів {} по {} шт., гравців {}", items, stack, players);
    measure(server, "до викидання", 100);

    for (int i = 0; i < players; ++i) {
        sessions[i]->push(throwItems(items / players + (i < items % players ? 1 : 0), stack));
    }
    measure(server, "викидання   ", 1);
    measure(server, "летять      ", 20);
    for (int i = 0; i < 60; ++i) {
        server.tick();  // хай усі впадуть
    }
    measure(server, "лежать      ", 200);

    sentBytes = 0;
    const auto start = std::chrono::steady_clock::now();
    sessions.push_back(join(server, 0.f));
    spdlog::error("ще один гравець зайшов за {:.1f} мс, {} КБ",
                  std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count(),
                  sentBytes.load() / 1024);
}
