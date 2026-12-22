#include "Session.hpp"

#include <spdlog/spdlog.h>
#include "protocol/BatchCodec.hpp"
#include <utility>

#include "protocol/BinaryStream.hpp"

namespace gc::server {
    void Session::push(std::vector<std::byte> batch) {
        std::lock_guard lock{mutex_};
        incoming_.push_back(std::move(batch));
    }

    void Session::setSender(Sender sender) {
        std::lock_guard lock{mutex_};
        sender_ = std::move(sender);
    }

    void Session::send(const std::vector<std::byte> &data) {
        Sender sender;
        {
            std::lock_guard lock{mutex_};
            sender = sender_; // копія під замком
        }


        if (!sender) {
            return;
        }
        try {
            sender(data);
        } catch (const std::exception &e) {
            spdlog::warn("не вдалося надіслати: {}", e.what());
        }
    }

    void Session::handleBatch(std::span<const std::byte> batch) {
        const auto plain = gc::protocol::decompress(batch);
        if (!plain) {
            spdlog::warn("не вдалося розпакувати батч");
            return;
        }

         protocol::BinaryReader reader{
            {reinterpret_cast<const std::uint8_t *>(plain->data()), plain->size()}
        };
        try {
            while (reader.remaining() > 0) {
                 protocol::BinaryReader packet{reader.bytes(reader.varuint())};
                using enum gc::protocol::PacketId;
                const auto id = static_cast<gc::protocol::PacketId>(packet.varuint() & 0x3ff);
                if (id != PLAYER_AUTH_INPUT) {
                    spdlog::info("пакет id={}, тіло {} байт", std::to_underlying(id), packet.remaining());
                }

                switch (id) {
                    case LOGIN:
                        handleLogin();
                        break;
                    case RESOURCE_PACK_CLIENT_RESPONSE:
                        handleResourcePackResponse(packet);
                        break;
                    case REQUEST_CHUNK_RADIUS:
                        handleChunkRadiusRequest();
                        break;
                    case SET_LOCAL_PLAYER_AS_INITIALIZED:
                        spdlog::info("гравець заспавнився!");
                        break;
                    default:
                        break;
                }
            }
        } catch (const std::out_of_range &e) {
            spdlog::warn("битий пакет: {}", e.what());
        }
    }

    void Session::sendPacket(protocol::PacketId id, std::span<const std::uint8_t> body) {
        send(protocol::encode(std::to_underlying(id), body));
    }

    void Session::handleLogin() {
        // токен поки НЕ перевіряється
        constexpr std::array<std::uint8_t, 4> LOGIN_SUCCESS{};
        sendPacket( protocol::PacketId::PLAY_STATUS, LOGIN_SUCCESS); // PlayStatus

        // 4 прапорці + UUID (16) + порожня версія + 0 паків
        constexpr std::array<std::uint8_t, 4 + 16 + 1 + 1> NO_PACKS{};
        sendPacket(protocol::PacketId::RESOURCE_PACKS_INFO, NO_PACKS); // ResourcePacksInfo
    }

    void Session::sendAll(const std::vector<protocol::Packet> &packets) {
        for (const auto &packet: packets) {
            sendPacket(static_cast<protocol::PacketId>(packet.id), packet.body);
        }
    }

    void Session::handleResourcePackResponse(gc::protocol::BinaryReader &packet) {
        constexpr std::uint64_t SEND_PACKS = 2;
        constexpr std::uint64_t COMPLETED = 3;

        const auto response = packet.varuint();
        spdlog::info("відповідь про ресурси: {}", response);

        if (response == SEND_PACKS) {
            constexpr std::array<std::uint8_t, 10> STACK{
                0x00, // паки не обов'язкові
                0x00, // паків немає
                0x01, '*', // версія базової гри
                0x00, 0x00, 0x00, 0x00, // експериментів немає (uint32)
                0x00, // експерименти не вмикались
                0x00
            }; // editor-паків немає
            sendPacket(gc::protocol::PacketId::RESOURCE_PACK_STACK, STACK); // ResourcePackStack
        } else if (response == COMPLETED) {
            sendAll(protocol::start_game_packets());
        }
    }

    void Session::handleChunkRadiusRequest() {
        sendAll(protocol::spawn_packets());
    }

    void Session::tick() {
        std::vector<std::vector<std::byte> > batches;
        {
            std::lock_guard lock{mutex_};
            batches.swap(incoming_);
        }

        for (const auto &batch: batches) {
            handleBatch(batch);
        }
    }
} // namespace gc::server
