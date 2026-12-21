#include <goodcore/net/identity.hpp>
#include <goodcore/protocol/spawn.hpp>

#include <asio.hpp>
#include <libdeflate.h>
#include <rtc/rtc.hpp>
#include <spdlog/spdlog.h>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <format>
#include <future>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace {

struct Session {
    std::shared_ptr<rtc::PeerConnection> peer;
    std::mutex mutex;
    std::vector<std::shared_ptr<rtc::DataChannel>> channels;
};

std::string remove_identity(std::string sdp) {
    if (auto pos = sdp.find("a=identity:"); pos != std::string::npos) {
        const auto end = sdp.find('\n', pos);
        sdp.erase(pos, end == std::string::npos ? end : end - pos + 1);
    }
    return sdp;
}

// length, then packet id 193 (c1 01)
bool is_network_settings_request(const rtc::binary& batch) {
    return batch.size() >= 3 && batch[1] == std::byte{0xc1} && batch[2] == std::byte{0x01};
}

void send_network_settings(rtc::DataChannel& channel) {
    constexpr unsigned char raw[] = {
        0x00,                     // fragment header
        0x0c,                     // packet length
        0x8f, 0x01,               // NetworkSettings
        0x00, 0x01,               // compression threshold 256
        0x00, 0x00,               // deflate
        0x00,                     // client throttle off
        0x00,                     // throttle threshold
        0x00, 0x00, 0x00, 0x00};  // throttle scalar
    const auto* begin = reinterpret_cast<const std::byte*>(raw);
    channel.send(rtc::binary(begin, begin + sizeof(raw)));
}

// batch after NetworkSettings: compression byte, then data
std::optional<rtc::binary> decompress(const rtc::binary& batch) {
    constexpr std::size_t limit = 4 * 1024 * 1024;
    if (batch.empty()) return std::nullopt;
    if (batch.front() == std::byte{0xff}) return rtc::binary(batch.begin() + 1, batch.end());
    if (batch.front() != std::byte{0x00}) return std::nullopt;

    std::unique_ptr<libdeflate_decompressor, decltype(&libdeflate_free_decompressor)> d{
        libdeflate_alloc_decompressor(), &libdeflate_free_decompressor};
    if (!d) return std::nullopt;

    rtc::binary out(limit);
    std::size_t size = 0;
    const auto result = libdeflate_deflate_decompress(
        d.get(), batch.data() + 1, batch.size() - 1, out.data(), out.size(), &size);
    if (result != LIBDEFLATE_SUCCESS) return std::nullopt;
    out.resize(size);
    return out;
}

std::optional<std::uint32_t> read_varuint(std::span<const std::byte>& in) {
    std::uint32_t value = 0;
    for (int shift = 0; shift < 35 && !in.empty(); shift += 7) {
        const auto byte = std::to_integer<std::uint32_t>(in.front());
        in = in.subspan(1);
        value |= (byte & 0x7f) << shift;
        if ((byte & 0x80) == 0) return value;
    }
    return std::nullopt;
}

// one uncompressed packet: fragment header, 0xff, length, id, body
void send_packet(rtc::DataChannel& channel, std::uint32_t id,
                 std::span<const std::uint8_t> body) {
    goodcore::protocol::BinaryWriter packet;
    packet.varuint(id);
    packet.bytes(body);

    goodcore::protocol::BinaryWriter batch;
    batch.u8(0x00);  // no more fragments
    batch.u8(0xff);  // not compressed
    batch.varuint(packet.data().size());
    batch.bytes(packet.data());

    const auto* begin = reinterpret_cast<const std::byte*>(batch.data().data());
    channel.send(rtc::binary(begin, begin + batch.data().size()));
}

void send_all(rtc::DataChannel& channel,
              const std::vector<goodcore::protocol::Packet>& packets) {
    for (const auto& p : packets) send_packet(channel, p.id, p.body);
}

void send_login_success(rtc::DataChannel& channel) {
    constexpr std::uint8_t body[] = {0x00, 0x00, 0x00, 0x00};
    send_packet(channel, 0x02, body);  // PlayStatus
}

void send_resource_packs_info(rtc::DataChannel& channel) {
    // 4 flags (false), empty template UUID, empty version, no packs
    constexpr std::uint8_t body[4 + 16 + 1 + 1] = {};
    send_packet(channel, 0x06, body);
}

void send_resource_pack_stack(rtc::DataChannel& channel) {
    constexpr std::uint8_t body[] = {
        0x00,                    // packs not required
        0x00,                    // no packs
        0x01, '*',               // base game version
        0x00, 0x00, 0x00, 0x00,  // no experiments (uint32)
        0x00,                    // experiments never toggled
        0x00};                   // no editor packs
    send_packet(channel, 0x07, body);
}

// a batch holds several packets: length, header, body
void handle_batch(rtc::DataChannel& channel, const rtc::binary& batch) {
    const auto plain = decompress(batch);
    if (!plain) {
        spdlog::warn("не вдалося розпакувати батч");
        return;
    }
    std::span<const std::byte> in{*plain};
    while (!in.empty()) {
        const auto length = read_varuint(in);
        if (!length || *length > in.size()) return;
        auto packet = in.first(*length);
        in = in.subspan(*length);

        const auto header = read_varuint(packet);
        if (!header) return;
        const auto id = *header & 0x3ff;
        // PlayerAuthInput (144) comes every tick
        if (id != 144) spdlog::info("пакет id={}, тіло {} байт", id, packet.size());

        if (id == 1) {  // Login, token NOT verified yet
            send_login_success(channel);
            send_resource_packs_info(channel);
        } else if (id == 8) {  // ResourcePackClientResponse
            const auto response = read_varuint(packet);
            if (!response) return;
            spdlog::info("відповідь про ресурси: {}", *response);
            if (*response == 2) send_resource_pack_stack(channel);
            if (*response == 3) send_all(channel, goodcore::protocol::start_game_packets());
        } else if (id == 69) {  // RequestChunkRadius
            send_all(channel, goodcore::protocol::spawn_packets());
        } else if (id == 113) {  // SetLocalPlayerAsInitialized
            spdlog::info("гравець заспавнився!");
        }
    }
}

std::string make_answer(Session& session, const std::string& offer) {
    session.peer = std::make_shared<rtc::PeerConnection>(rtc::Configuration{});
    auto gathered = std::make_shared<std::promise<void>>();
    auto done = gathered->get_future();

    session.peer->onGatheringStateChange([gathered](rtc::PeerConnection::GatheringState state) {
        if (state == rtc::PeerConnection::GatheringState::Complete) gathered->set_value();
    });

    session.peer->onDataChannel([&session](std::shared_ptr<rtc::DataChannel> channel) {
        const auto label = channel->label();
        spdlog::info("data channel: {}", label);
        std::weak_ptr<rtc::DataChannel> weak = channel;
        channel->onMessage(
            [label, weak, compressed = false, buffer = rtc::binary{}](rtc::message_variant message) mutable {
                const auto* data = std::get_if<rtc::binary>(&message);
                if (!data || data->empty()) return;

                // first byte: number of fragments still to come
                buffer.insert(buffer.end(), data->begin() + 1, data->end());
                if (buffer.size() > 4 * 1024 * 1024) {
                    buffer.clear();
                    return;
                }
                if (data->front() != std::byte{0}) return;

                if (auto ch = weak.lock()) {
                    if (compressed) {
                        handle_batch(*ch, buffer);
                    } else if (is_network_settings_request(buffer)) {
                        send_network_settings(*ch);
                        compressed = true;
                    }
                }
                buffer.clear();
            });
        std::lock_guard lock{session.mutex};
        session.channels.push_back(std::move(channel));
    });

    // libdatachannel creates the answer automatically
    session.peer->setRemoteDescription(rtc::Description{remove_identity(offer), "offer"});

    if (done.wait_for(std::chrono::seconds{5}) != std::future_status::ready)
        throw std::runtime_error("ICE gathering timeout");

    return std::string(session.peer->localDescription().value());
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

int main() {
    using asio::ip::tcp;

    constexpr std::size_t max_request = 64 * 1024;
    constexpr std::string_view status =
        R"({"name":"goodcore","protocol":2225,"version":"1.26.60",)"
        R"("level":"world","players":0,"maxPlayers":10,"gameType":0})";

    const goodcore::net::ServerIdentity identity{"server_key.pem"};
    std::vector<std::unique_ptr<Session>> sessions;

    asio::io_context io;
    tcp::acceptor acceptor{io, {tcp::v4(), 19132}};
    spdlog::info("goodcore: TCP 19132");

    for (;;) {
        auto socket = acceptor.accept();
        asio::error_code ec;
        std::string data;

        const auto header_len = asio::read_until(
            socket, asio::dynamic_buffer(data, max_request), "\r\n\r\n", ec);
        if (ec) continue;  // TLS probe

        if (data.starts_with("GET /v1/join")) {
            reply(socket, "application/json", status);
            continue;
        }
        if (!data.starts_with("POST /v1/join/")) continue;

        std::size_t length = 0;
        // temporary, replace with a real HTTP parser
        if (auto pos = data.find("Content-Length: "); pos != std::string::npos)
            length = std::strtoul(data.c_str() + pos + 16, nullptr, 10);
        if (length > max_request - header_len) continue;

        const auto total = header_len + length;
        if (data.size() < total)
            asio::read(socket, asio::dynamic_buffer(data, max_request),
                       asio::transfer_exactly(total - data.size()), ec);
        if (ec) continue;
#Dont push the horshes
        try {
            auto session = std::make_unique<Session>();
            const auto answer = make_answer(*session, data.substr(header_len));
            reply(socket, "application/sdp", identity.sign_answer(answer));
            sessions.push_back(std::move(session));
            spdlog::info("SDP answer надіслано");
        } catch (const std::exception& e) {
            spdlog::error("join: {}", e.what());
        }
    }
}
