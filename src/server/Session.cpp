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

    void Session::send(const std::vector<std::byte>& data) {

        Sender sender;
        {
            std::lock_guard lock{mutex_};
            sender = sender_;  // копія під замком
        }


        if (!sender) {
            return;
        }
        try {
            sender(data);
        } catch (const std::exception& e) {
            spdlog::warn("не вдалося надіслати: {}", e.what());
        }

    }

    void Session::handleBatch(std::span<const std::byte> batch) {
        const auto plain = gc::protocol::decompress(batch);
        if (!plain) {
            spdlog::warn("не вдалося розпакувати батч");
            return;
        }

        gc::protocol::BinaryReader reader{
            {reinterpret_cast<const std::uint8_t*>(plain->data()), plain->size()}};
        try {
            while (reader.remaining() > 0) {
                gc::protocol::BinaryReader packet{reader.bytes(reader.varuint())};
                const auto id = packet.varuint() & 0x3ff;
                if (id != 144) {
                    spdlog::info("tick: пакет id={}, тіло {} байт", id, packet.remaining());
                }
                
                if (id == 1) {
                    handleLogin();
                } else if (id == 8) {
                    handleResourcePackResponse(packet);
                } else if (id == 69) {   // RequestChunkRadius
                    handleChunkRadiusRequest();
                } else if (id == 113) {  // SetLocalPlayerAsInitialized
                    spdlog::info("гравець заспавнився!");
                }

            }
        } catch (const std::out_of_range& e) {
            spdlog::warn("битий пакет: {}", e.what());
        }
    }

    void Session::sendPacket(std::uint32_t id, std::span<const std::uint8_t> body) {

        send(gc::protocol::encode(id, body));
    }

        void Session::handleLogin() {
            // токен поки НЕ перевіряється
            constexpr std::array<std::uint8_t, 4> LOGIN_SUCCESS{};
            sendPacket(0x02, LOGIN_SUCCESS);  // PlayStatus

            // 4 прапорці + UUID (16) + порожня версія + 0 паків
            constexpr std::array<std::uint8_t, 4 + 16 + 1 + 1> NO_PACKS{};
            sendPacket(0x06, NO_PACKS);  // ResourcePacksInfo
        }

    void Session::sendAll(const std::vector<gc::protocol::Packet>& packets) {
        for (const auto& packet : packets) {
            sendPacket(packet.id, packet.body);
        }
    }

    void Session::handleResourcePackResponse(gc::protocol::BinaryReader& packet) {
        constexpr std::uint64_t SEND_PACKS = 2;
        constexpr std::uint64_t COMPLETED = 3;

        const auto response = packet.varuint();
        spdlog::info("відповідь про ресурси: {}", response);

        if (response == SEND_PACKS) {
            constexpr std::array<std::uint8_t, 10> STACK{
                0x00,                    // паки не обов'язкові
                0x00,                    // паків немає
                0x01, '*',               // версія базової гри
                0x00, 0x00, 0x00, 0x00,  // експериментів немає (uint32)
                0x00,                    // експерименти не вмикались
                0x00};                   // editor-паків немає
            sendPacket(0x07, STACK);     // ResourcePackStack
        } else if (response == COMPLETED) {
            sendAll(gc::protocol::start_game_packets());
        }
    }

    void Session::handleChunkRadiusRequest() {
        sendAll(gc::protocol::spawn_packets());
    }

    void Session::tick() {
        std::vector<std::vector<std::byte>> batches;
        {
            std::lock_guard lock{mutex_};
            batches.swap(incoming_);
        }

        for (const auto& batch : batches) {
            handleBatch(batch);
        }
    }

}  // namespace gc::server