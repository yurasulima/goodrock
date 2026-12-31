#include <catch2/catch_test_macros.hpp>
#include <chrono>
#include <cmath>
#include <set>
#include <thread>
#include <utility>

#include "Client.hpp"
#include "world/block/Blocks.hpp"

using namespace gc;

namespace {
    // порожні чанки, щоб тест не чекав на рельєф
    class EmptyGenerator : public world::Generator {
    public:
        world::Chunk generate(int, int) const override {
            return world::Chunk{world::airBlock()};
        }
        int surfaceHeight(int, int) const override {
            return 63;
        }
        core::BlockPos spawn() const override {
            return {8, 64, 8};
        }
    };

    // Те, що клієнт справді тримає в пам'яті: лише коло навколо центру, який прислав сервер.
    // Чанк поза колом він викидає, навіть якщо той щойно прийшов
    class View {
    public:
        void read(const std::vector<test::Received>& packets) {
            for (const auto& packet : packets) {
                auto reader = packet.reader();
                if (packet.id == protocol::PacketId::NETWORK_CHUNK_PUBLISHER_UPDATE) {
                    x_ = static_cast<int>(reader.varint());
                    reader.varint();
                    z_ = static_cast<int>(reader.varint());
                    radius_ = static_cast<int>(reader.varuint());
                    std::erase_if(chunks_, [this](const auto& chunk) { return !keeps(chunk.first, chunk.second); });
                } else if (packet.id == protocol::PacketId::LEVEL_CHUNK) {
                    const int cx = static_cast<int>(reader.varint());
                    const int cz = static_cast<int>(reader.varint());
                    ++received_;
                    if (keeps(cx, cz)) {
                        chunks_.emplace(cx, cz);
                    }
                }
            }
        }

        // скільки чанків бракує в колі навколо гравця
        int missing(int cx, int cz, int radius) const {
            int count = 0;
            for (int dx = -radius; dx <= radius; ++dx) {
                for (int dz = -radius; dz <= radius; ++dz) {
                    count += dx * dx + dz * dz <= radius * radius && !chunks_.contains({cx + dx, cz + dz});
                }
            }
            return count;
        }
        int received() const {
            return received_;
        }

    private:
        bool keeps(int cx, int cz) const {
            const double dx = cx * 16 + 8 - x_;
            const double dz = cz * 16 + 8 - z_;
            return std::sqrt(dx * dx + dz * dz) <= radius_;
        }

        std::set<std::pair<int, int>> chunks_;
        int x_ = 0, z_ = 0, radius_ = 0;
        int received_ = 0;
    };
}  // namespace

TEST_CASE("після польоту в клієнта є всі чанки навколо, в який бік не лети") {
    constexpr int RADIUS = 10;
    for (const auto& [dx, dz] : {std::pair{1.f, 0.f}, {0.f, -1.f}, {0.7f, 0.7f}, {-0.7f, 0.7f}, {-0.4f, -0.9f}}) {
        CAPTURE(dx, dz);
        server::Server server{std::make_shared<storage::MemoryStore>(), std::make_shared<EmptyGenerator>()};
        test::Client client;
        client.join(server, RADIUS);
        View view;
        view.read(client.take());

        protocol::Vec3 feet{8.f, 64.f, 8.f};
        // Чанки готує фоновий потік, і скільки це триває, залежить від комп'ютера. Тому чекаємо не кілька тіків,
        // а поки прийде все; якщо сервер справді загубив чанк, його не буде й через 10 секунд
        const auto missingAfterWait = [&] {
            const int cx = static_cast<int>(std::floor(feet.x)) >> 4;
            const int cz = static_cast<int>(std::floor(feet.z)) >> 4;
            const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{10};
            do {
                client.move(feet);
                server.tick();
                std::this_thread::sleep_for(std::chrono::milliseconds{1});
                view.read(client.take());
            } while (view.missing(cx, cz, RADIUS) > 0 && std::chrono::steady_clock::now() < deadline);
            return view.missing(cx, cz, RADIUS);
        };
        CHECK(missingAfterWait() == 0);

        for (int i = 0; i < 900; ++i) {
            feet.x += dx * 0.5f;
            feet.z += dz * 0.5f;
            client.move(feet);
            server.tick();
            view.read(client.take());
        }
        const int cx = static_cast<int>(std::floor(feet.x)) >> 4;
        const int cz = static_cast<int>(std::floor(feet.z)) >> 4;
        CHECK(std::abs(cx) + std::abs(cz) > 20);  // справді полетіли, а не застрягли
        CHECK(missingAfterWait() == 0);
        // і назад тією самою дорогою
        for (int i = 0; i < 300; ++i) {
            feet.x -= dx * 0.5f;
            feet.z -= dz * 0.5f;
            client.move(feet);
            server.tick();
            view.read(client.take());
        }
        CHECK(missingAfterWait() == 0);
    }
}
