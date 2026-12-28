#include "Signaling.hpp"

#include <spdlog/spdlog.h>

#include <algorithm>
#include <cctype>
#include <charconv>
#include <format>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <thread>
#include <utility>
#include "game/PlayerData.hpp"
#include <nlohmann/json.hpp>
#include "core/Process.hpp"
#include "protocol/Constants.hpp"

namespace gc::net {
    namespace {

        constexpr std::size_t MAX_REQUEST = 64 * 1024;
        constexpr std::size_t MAX_CLIENTS = 64;
        constexpr std::chrono::seconds READ_TIMEOUT{5};  // на весь запит


        std::string statusOf(const std::string& motd, std::size_t players, std::size_t maxPlayers) {
            const nlohmann::ordered_json status{{"name", motd},
                                                {"protocol", protocol::PROTOCOL_VERSION},
                                                {"version", protocol::GAME_VERSION},
                                                {"level", "world"},
                                                {"players", players},
                                                {"maxPlayers", maxPlayers},
                                                {"gameType", std::to_underlying(game::newPlayer().mode)}};
            return status.dump();
        }

        // 0, якщо заголовка немає; nullopt, якщо значення зіпсоване
        std::optional<std::size_t> contentLength(std::string headers) {
            std::ranges::transform(headers, headers.begin(),
                                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            constexpr std::string_view NAME = "\r\ncontent-length:";
            auto pos = headers.find(NAME);
            if (pos == std::string::npos) {
                return 0;
            }
            pos = headers.find_first_not_of(" \t", pos + NAME.size());
            if (pos == std::string::npos) {
                return std::nullopt;
            }
            std::size_t length = 0;
            const auto result = std::from_chars(headers.data() + pos, headers.data() + headers.size(), length);
            if (result.ec != std::errc{}) {
                return std::nullopt;
            }
            return length;
        }

        // виконує одну async-операцію до дедлайну; false при помилці чи таймауті
        template <typename Start>
        bool await(asio::io_context& io, asio::ip::tcp::socket& socket, std::chrono::steady_clock::time_point deadline,
                   Start start) {
            asio::error_code result = asio::error::would_block;
            start([&result](const asio::error_code& ec, auto...) { result = ec; });
            io.restart();
            io.run_until(deadline);
            if (!io.stopped()) {
                asio::error_code ignored;
                socket.close(ignored);
                io.run();  // дочекатися скасованого handler
                return false;
            }
            return !result;
        }

        void reply(asio::ip::tcp::socket& socket, std::string_view type, std::string_view body) {
            const auto response = std::format(
                    "HTTP/1.1 200 OK\r\nContent-Type: {}\r\n"
                    "Content-Length: {}\r\nConnection: close\r\n\r\n{}",
                    type, body.size(), body);
            asio::error_code ec;
            asio::write(socket, asio::buffer(response), ec);
        }

    }  // namespace

    Signaling::Signaling(server::Server& server, const std::string& keyPath, std::string motd)
        : server_{server}, identity_{keyPath}, motd_{std::move(motd)} {}

    Signaling::~Signaling() {
        std::unique_lock lock{mutex_};
        finished_.wait(lock, [this] { return activeClients_ == 0; });
    }

    void Signaling::run(std::uint16_t port, const std::function<void()>& onListening) {
        using asio::ip::tcp;

        asio::io_context io;
        tcp::acceptor acceptor{io, {tcp::v4(), port}};
        onListening();

        const auto release = [this] {
            std::lock_guard lock{mutex_};
            --activeClients_;
            finished_.notify_all();  // під замком: деструктор не випередить
        };

        for (;;) {
            auto client = std::make_unique<Client>();
            asio::error_code ec = asio::error::would_block;  // ще ніхто не підключився
            acceptor.async_accept(client->socket, [&ec](const asio::error_code& result) { ec = result; });
            io.restart();
            while (ec == asio::error::would_block) {
                io.run_for(std::chrono::milliseconds{200});
                if (core::shutdownRequested()) {
                    acceptor.close();
                    io.run();  // дочекатися скасованого handler
                    return;
                }
            }
            if (ec) {
                spdlog::warn("не вдалося прийняти з'єднання: {}", ec.message());
                std::this_thread::sleep_for(std::chrono::milliseconds{100});
                continue;
            }
            {
                std::lock_guard lock{mutex_};
                if (activeClients_ >= MAX_CLIENTS) {
                    continue;  // сокет закриється сам
                }
                ++activeClients_;
            }
            try {
                std::thread{[this, release](std::unique_ptr<Client> owned) {
                                handle(*owned);
                                owned.reset();
                                release();
                            },
                            std::move(client)}
                        .detach();
            } catch (const std::system_error& e) {
                release();
                spdlog::error("не вдалося створити потік: {}", e.what());
            }
        }
    }

    void Signaling::handle(Client& client) {
        auto& [io, socket] = client;
        const auto deadline = std::chrono::steady_clock::now() + READ_TIMEOUT;
        try {
            asio::error_code ec;

            // TLS починається з 0x16: закриваємо, клієнт перейде на HTTP
            char first{};
            if (!await(io, socket, deadline,
                       [&](auto handler) {
                           socket.async_receive(asio::buffer(&first, 1), asio::socket_base::message_peek, handler);
                       }) ||
                first == 0x16) {
                return;
            }

            std::string data;
            if (!await(io, socket, deadline, [&](auto handler) {
                    asio::async_read_until(socket, asio::dynamic_buffer(data, MAX_REQUEST), "\r\n\r\n", handler);
                })) {
                return;
            }
            const auto headerLength = data.find("\r\n\r\n") + 4;
            spdlog::info("запит: {}", data.substr(0, data.find('\r')));

            if (data.starts_with("GET /v1/join")) {
                reply(socket, "application/json", statusOf(motd_, server_.playerCount(), server_.maxPlayers()));
                return;
            }
            if (!data.starts_with("POST /v1/join/")) {
                return;
            }

            const auto length = contentLength(data.substr(0, headerLength));
            if (!length || *length > MAX_REQUEST - headerLength) {
                return;
            }

            const auto total = headerLength + *length;
            if (data.size() < total && !await(io, socket, deadline, [&](auto handler) {
                    asio::async_read(socket, asio::dynamic_buffer(data, MAX_REQUEST),
                                     asio::transfer_exactly(total - data.size()), handler);
                })) {
                return;
            }

            join(socket, data.substr(headerLength, *length));
        } catch (const std::exception& e) {
            spdlog::error("не вдалося підключити гравця: {}", e.what());
        }
    }

    void Signaling::join(asio::ip::tcp::socket& socket, const std::string& offer) {
        using namespace std::chrono;
        const auto now = duration_cast<seconds>(system_clock::now().time_since_epoch()).count();
        // виняток, якщо гравець не той, за кого себе видає: тоді з'єднання не буде
        auto player = verifyOffer(offer, [this](const std::string& id) { return keys_.find(id); }, now);

        const auto connection = std::make_shared<Connection>();
        connection->session()->setIdentity(std::move(player));
        const auto answer = identity_.signAnswer(connection->answer(offer));
        {
            std::lock_guard lock{mutex_};
            std::erase_if(connections_, [](const auto& old) { return old->isClosed(); });
        }
        // після прибирання: щойно відключений ще має встигнути отримати повідомлення
        server_.addSession(connection->session());  // виняток, якщо дані гравця не читаються
        reply(socket, "application/sdp", answer);

        std::lock_guard lock{mutex_};
        connections_.push_back(connection);
        spdlog::info("SDP answer надіслано");
    }

}  // namespace gc::net
