#include "Session.hpp"

#include <spdlog/spdlog.h>
#include "protocol/BatchCodec.hpp"
#include <utility>
#include "protocol/packets/ResourcePacksInfoPacket.hpp"
#include "protocol/packets/ResourcePackStackPacket.hpp"
#include "protocol/BinaryStream.hpp"
#include "protocol/Constants.hpp"
#include "protocol/packets/ChunkRadiusUpdatedPacket.hpp"
#include "protocol/packets/CreativeContentPacket.hpp"
#include "protocol/packets/ItemRegistryPacket.hpp"
#include "protocol/packets/JigsawStructureDataPacket.hpp"
#include "protocol/packets/LevelChunkPacket.hpp"
#include "protocol/packets/NetworkChunkPublisherUpdatePacket.hpp"
#include "protocol/packets/PlayStatusPacket.hpp"
#include "protocol/packets/StartGamePacket.hpp"
#include "protocol/packets/VoxelShapesPacket.hpp"
#include "world/FlatGenerator.hpp"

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

    void Session::sendPacket(const gc::protocol::Packet& packet) {
        gc::protocol::BinaryWriter writer;
        packet.write(writer);

        sendPacket(packet.id(), writer.data());
    }

    void Session::sendPacket(protocol::PacketId id, std::span<const std::uint8_t> body) {
        send(protocol::encode(std::to_underlying(id), body));
    }

    void Session::handleLogin() {


        using Status = gc::protocol::PlayStatusPacket::Status;
        sendPacket(gc::protocol::PlayStatusPacket{Status::LOGIN_SUCCESS});



        sendPacket(gc::protocol::ResourcePacksInfoPacket{});
    }

    void Session::sendAll(const std::vector<protocol::Packet> &packets) {
        for (const auto &packet: packets) {
            sendPacket(packet);
        }
    }

    void Session::handleResourcePackResponse(gc::protocol::BinaryReader &packet) {
        constexpr std::uint64_t SEND_PACKS = 2;
        constexpr std::uint64_t COMPLETED = 3;

        const auto response = packet.varuint();
        spdlog::info("відповідь про ресурси: {}", response);

        if (response == SEND_PACKS) {
            sendPacket(gc::protocol::ResourcePackStackPacket{});
        } else if (response == COMPLETED) {

            sendPacket(protocol::JigsawStructureDataPacket{});
            sendPacket(protocol::VoxelShapesPacket{});
            sendPacket(protocol::StartGamePacket{});
            sendPacket(protocol::ItemRegistryPacket{});
        }
    }

    void Session::handleChunkRadiusRequest() {
        using protocol::CHUNK_RADIUS;

        sendPacket(protocol::ChunkRadiusUpdatedPacket{CHUNK_RADIUS});
        sendPacket(protocol::NetworkChunkPublisherUpdatePacket{8, 18, 8, CHUNK_RADIUS * 16});

        const auto payload = world::flatChunkPayload();
        for (int x = -CHUNK_RADIUS; x <= CHUNK_RADIUS; ++x) {
            for (int z = -CHUNK_RADIUS; z <= CHUNK_RADIUS; ++z) {
                sendPacket(protocol::LevelChunkPacket{x, z, payload});
            }
        }

        using Status = protocol::PlayStatusPacket::Status;
        sendPacket(protocol::PlayStatusPacket{Status::PLAYER_SPAWN});
        sendPacket(protocol::CreativeContentPacket{});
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
