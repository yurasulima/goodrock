#include <spdlog/spdlog.h>

#include <algorithm>
#include <chrono>
#include <utility>
#include <vector>
#include <atomic>
#include "protocol/BatchCodec.hpp"
#include "protocol/BinaryStream.hpp"
#include "server/Server.hpp"

using namespace gc;
using protocol::PacketId;

// батч у тому вигляді, в якому його отримує Session
static std::vector<std::byte> batch(PacketId id, const protocol::BinaryWriter& body = {}) {
    auto out = protocol::encode(std::to_underlying(id), body.data());
    out.erase(out.begin());  // байт фрагмента прибирає Connection
    return out;
}

int main() {
    spdlog::set_level(spdlog::level::warn);

    constexpr int PLAYERS = 10000;
    server::Server server;  // start() не викликаємо: тікаємо самі
    std::vector<std::shared_ptr<server::Session>> sessions;
    std::atomic<std::size_t> bytes = 0;

    protocol::BinaryWriter input;
    input.f32(0.f);
    input.f32(0.f);
    input.vec3({8.f, 19.62f, 8.f});

    protocol::BinaryWriter packs, radius;
    packs.varuint(3);  // COMPLETED
    radius.varint(4);
    radius.u8(4);

    for (int i = 0; i < PLAYERS; ++i) {
        auto s = std::make_shared<server::Session>();
        s->setSender([&bytes](const std::vector<std::byte>& data) { bytes += data.size(); });
        s->push(batch(PacketId::LOGIN));
        s->push(batch(PacketId::RESOURCE_PACK_CLIENT_RESPONSE, packs));
        s->push(batch(PacketId::REQUEST_CHUNK_RADIUS, radius));
        s->push(batch(PacketId::SET_LOCAL_PLAYER_AS_INITIALIZED));
        server.addSession(s);
        sessions.push_back(std::move(s));
    }

    const auto measure = [&server] {
        const auto start = std::chrono::steady_clock::now();
        server.tick();
        return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    };

    const double join = measure();
    spdlog::warn("вхід {} гравців: {:.3f} мс, {} КБ", PLAYERS, join, bytes.load() / 1024);

    std::vector<double> times;
    for (int t = 0; t < 1000; ++t) {
        for (const auto& s : sessions) {
            s->push(batch(PacketId::PLAYER_AUTH_INPUT, input));
        }
        times.push_back(measure());
    }
    const auto worst = std::ranges::max_element(times) - times.begin();
    spdlog::warn("найгірший тік №{}", worst);
    std::ranges::sort(times);
    spdlog::warn("тік: p50={:.3f} p99={:.3f} max={:.3f} мс", times[500], times[990], times.back());
}