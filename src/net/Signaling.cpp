#include "Signaling.hpp"

#include <spdlog/spdlog.h>

#include <algorithm>
#include <cctype>
#include <charconv>
#include <format>
#include <optional>
#include <string_view>
#include <thread>
#include <utility>

namespace gc::net {
    namespace {

        constexpr std::size_t MAX_REQUEST = 64 * 1024;
        constexpr std::string_view STATUS =
            R"({"name":"goodcore","protocol":2225,"version":"1.26.60",)"
            R"("level":"world","players":0,"maxPlayers":10,"gameType":0})";

        // 0, якщо заголовка немає; nullopt, якщо значення зіпсоване
        std::optional<std::size_t> contentLength(std::string headers) {
            std::ranges::transform(headers, headers.begin(), [](unsigned char c) {
                return static_cast<char>(std::tolower(c));
            });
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
            const auto result =
                std::from_chars(headers.data() + pos, headers.data() + headers.size(), length);
            if (result.ec != std::errc{}) {
                return std::nullopt;
            }
            return length;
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

    Signaling::Signaling(server::Server& server, const std::string& keyPath)
        : server_{server}, identity_{keyPath} {}

    void Signaling::run(std::uint16_t port) {
        using asio::ip::tcp;

        asio::io_context io;
        tcp::acceptor acceptor{io, {tcp::v4(), port}};
        spdlog::info("goodcore: TCP {}", port);

        for (;;) {
            std::thread{[this](tcp::socket socket) { handle(std::move(socket)); },
                        acceptor.accept()}
                .detach();
        }
    }

    void Signaling::handle(asio::ip::tcp::socket socket) {
        try {
            asio::error_code ec;

            // TLS починається з 0x16: закриваємо, клієнт перейде на HTTP
            char first{};
            socket.receive(asio::buffer(&first, 1), asio::socket_base::message_peek, ec);
            if (ec || first == 0x16) {
                return;
            }

            std::string data;
            const auto headerLength = asio::read_until(
                socket, asio::dynamic_buffer(data, MAX_REQUEST), "\r\n\r\n", ec);
            if (ec) {
                return;
            }
            spdlog::info("запит: {}", data.substr(0, data.find('\r')));

            if (data.starts_with("GET /v1/join")) {
                reply(socket, "application/json", STATUS);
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
            if (data.size() < total) {
                asio::read(socket, asio::dynamic_buffer(data, MAX_REQUEST),
                           asio::transfer_exactly(total - data.size()), ec);
            }
            if (ec) {
                return;
            }

            join(socket, data.substr(headerLength, *length));
        } catch (const std::exception& e) {
            spdlog::error("join: {}", e.what());
        }
    }

    void Signaling::join(asio::ip::tcp::socket& socket, const std::string& offer) {
        const auto connection = std::make_shared<Connection>();
        const auto answer = connection->answer(offer);
        reply(socket, "application/sdp", identity_.signAnswer(answer));
        server_.addSession(connection->session());

        std::lock_guard lock{mutex_};
        std::erase_if(connections_, [](const auto& old) { return old->isClosed(); });
        connections_.push_back(connection);
        spdlog::info("SDP answer надіслано");
    }

}  // namespace gc::net
