#include "Session.hpp"

#include <spdlog/spdlog.h>
#include <algorithm>
#include <cstdlib>
#include <utility>
#include <tracy/Tracy.hpp>

#include "protocol/BatchCodec.hpp"
#include "protocol/BinaryStream.hpp"
#include "protocol/Constants.hpp"
#include "protocol/packets/AddActorPacket.hpp"
#include "protocol/packets/ChunkRadiusUpdatedPacket.hpp"
#include "protocol/packets/CreativeContentPacket.hpp"
#include "protocol/packets/ItemRegistryPacket.hpp"
#include "protocol/packets/JigsawStructureDataPacket.hpp"
#include "protocol/packets/LevelChunkPacket.hpp"
#include "protocol/packets/NetworkChunkPublisherUpdatePacket.hpp"
#include "protocol/packets/PlayStatusPacket.hpp"
#include "protocol/packets/RequestChunkRadiusPacket.hpp"
#include "protocol/packets/ResourcePackClientResponsePacket.hpp"
#include "protocol/packets/ResourcePackStackPacket.hpp"
#include "protocol/packets/ResourcePacksInfoPacket.hpp"
#include "protocol/packets/StartGamePacket.hpp"
#include "protocol/packets/VoxelShapesPacket.hpp"
#include "world/Chunk.hpp"
#include "world/FlatGenerator.hpp"
#include <cmath>

#include "protocol/packets/TextPacket.hpp"

namespace gc::server {
    void Session::push(std::vector<std::byte> batch) {
        ZoneScoped;
        const auto plain = protocol::decompress(batch);
        if (!plain) {
            spdlog::warn("не вдалося розпакувати батч");
            return;
        }

        std::vector<RawPacket> parsed;
        protocol::BinaryReader reader{{reinterpret_cast<const std::uint8_t *>(plain->data()), plain->size()}};
        try {
            while (reader.remaining() > 0) {
                protocol::BinaryReader packet{reader.bytes(reader.varuint())};
                const auto id = static_cast<protocol::PacketId>(packet.varuint() & 0x3ff);
                const auto body = packet.bytes(packet.remaining());
                parsed.push_back({id, {body.begin(), body.end()}});
            }
        } catch (const std::out_of_range &e) {
            spdlog::warn("битий пакет: {}", e.what());
        }

        std::lock_guard lock{mutex_};
        std::ranges::move(parsed, std::back_inserter(incoming_));
    }

    void Session::setSender(Sender sender) {
        std::lock_guard lock{mutex_};
        sender_ = std::move(sender);
    }

    void Session::flush() {
        for (auto &queued: queued_) {
            for (const auto &message: queued.before.take()) {
                send(message);
            }
            for (const auto &message: *queued.cached) {
                send(message);
            }
        }
        queued_.clear();

        for (const auto &message: outgoing_.take()) {
            send(message);
        }
    }

    void Session::sendCenter(int x, int y, int z) {
        sendPacket(protocol::NetworkChunkPublisherUpdatePacket{
            x, y, z, static_cast<std::uint32_t>(sentRadius_ * world::Chunk::SIZE)
        });
    }

    void Session::sendChunk(int cx, int cz) {
        const auto data = cache_->payload(cx, cz);
        sendPacket(protocol::LevelChunkPacket{cx, cz, data});
    }

    void Session::send(const std::vector<std::byte> &data) {
        ZoneScoped;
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

    void Session::handlePacket(const RawPacket &raw) {
        ZoneScoped;
        protocol::BinaryReader packet{raw.body};
        using enum protocol::PacketId;

        if (raw.id != PLAYER_AUTH_INPUT) {
            spdlog::debug("пакет id={}, тіло {} байт", std::to_underlying(raw.id), packet.remaining());
        }

        try {
            switch (raw.id) {
                case LOGIN:
                    if (state_ == State::LOGIN) {
                        handleLogin();
                    }
                    break;
                case RESOURCE_PACK_CLIENT_RESPONSE:
                    if (state_ == State::RESOURCE_PACKS) {
                        handleResourcePackResponse(packet);
                    }
                    break;
                case REQUEST_CHUNK_RADIUS:
                    if (state_ == State::SPAWNING || state_ == State::IN_GAME) {
                        handleChunkRadiusRequest(packet);
                    }
                    break;
                case SET_LOCAL_PLAYER_AS_INITIALIZED:
                    if (state_ == State::SPAWNING) {
                        state_ = State::IN_GAME;

                        spdlog::info("гравець заспавнився!");
                    }
                    break;
                case PLAYER_AUTH_INPUT:
                    if (state_ == State::IN_GAME) {
                        packet.f32(); // pitch
                        packet.f32(); // yaw
                        auto p = packet.vec3();
                        // клієнту не довіряємо: NaN зламає просторову сітку
                        if (std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z)) {
                            p.y -= 1.62f; // клієнт шле висоту очей
                            position_ = p;
                        }
                    }
                    break;
                case TEXT:
                    if (state_ == State::IN_GAME) {
                        packet.boolean();  // localize
                        packet.u8();       // категорія
                        if (packet.u8() != protocol::TextPacket::CHAT) {
                            break;
                        }
                        packet.string();   // ім'я від клієнта: не довіряємо, ігноруємо
                        auto message = packet.string();
                        // прибираємо керуючі символи (UTF-8 не зачіпається)
                        std::erase_if(message, [](unsigned char c) { return c < 32 || c == 127; });
                        if (!message.empty() && message.size() <= 512 && chat_.size() < 4) {
                            chat_.push_back(std::move(message));
                        }
                    }
                    break;
                case PLAYER_ACTION:
                    if (state_ == State::IN_GAME) {
                        packet.varuint(); // runtime id
                        const auto action = packet.varint();
                        const int x = static_cast<int>(packet.varint());
                        const int y = static_cast<int>(packet.varint());
                        const int z = static_cast<int>(packet.varint());
                        spdlog::info("дія {} над блоком {} {} {}", action, x, y, z);
                        constexpr int CREATIVE_DESTROY = 13;
                        if (action == CREATIVE_DESTROY && breaks_.size() < 64) {
                            breaks_.push_back({.x = x, .y = y, .z = z});
                        }
                    }
                    break;

                default:
                    break;
            }
        } catch (const std::out_of_range &e) {
            spdlog::warn("битий пакет: {}", e.what());
        }
    }

    void Session::sendPacket(const protocol::OutboundPacket &packet) {
        ZoneScoped;
        protocol::BinaryWriter writer;
        packet.write(writer);

        outgoing_.add(std::to_underlying(packet.id()), writer.data());
    }

    void Session::handleChunkRadiusRequest(protocol::BinaryReader &reader) {
        protocol::RequestChunkRadiusPacket request;
        request.read(reader);
        spdlog::info("клієнт просить радіус {}", request.radius());

        // більше за CHUNK_RADIUS сервер поки не дає
        const auto radius = std::clamp(request.radius(), 1, protocol::CHUNK_RADIUS);
        sendPacket(protocol::ChunkRadiusUpdatedPacket{radius});

        if (radius == sentRadius_) {
            return;
        }
        const bool firstTime = sentRadius_ == 0;
        sendChunks(radius);

        if (firstTime) {
            using Status = protocol::PlayStatusPacket::Status;
            sendPacket(protocol::PlayStatusPacket{Status::PLAYER_SPAWN});
            sendPacket(protocol::CreativeContentPacket{});
        }
    }

    // надсилає лише чанки, яких клієнт ще не має
    void Session::sendChunks(std::int32_t radius) {
        ZoneScoped;
        sendPacket(protocol::NetworkChunkPublisherUpdatePacket{
            protocol::SPAWN_X, protocol::PLAYER_SPAWN_Y, protocol::SPAWN_Z,
            static_cast<std::uint32_t>(radius * world::Chunk::SIZE)
        });

        if (sentRadius_ == 0) {
            // перший вхід: беремо готові стиснуті байти
            queued_.push_back({std::exchange(outgoing_, {}), &cache_->get(radius)});
        } else {
            for (int x = -radius; x <= radius; ++x) {
                for (int z = -radius; z <= radius; ++z) {
                    if (std::abs(x) > sentRadius_ || std::abs(z) > sentRadius_) {
                        const auto data = cache_->payload(x, z);
                        sendPacket(protocol::LevelChunkPacket{x, z, data});
                    }
                }
            }
        }
        sentRadius_ = radius;
    }

    void Session::handleLogin() {
        using Status = protocol::PlayStatusPacket::Status;
        sendPacket(protocol::PlayStatusPacket{Status::LOGIN_SUCCESS});
        sendPacket(protocol::ResourcePacksInfoPacket{});
        state_ = State::RESOURCE_PACKS;
    }

    void Session::handleResourcePackResponse(protocol::BinaryReader &reader) {
        using Status = protocol::ResourcePackClientResponsePacket::Status;

        protocol::ResourcePackClientResponsePacket response;
        response.read(reader);
        spdlog::info("відповідь про ресурси: {}", std::to_underlying(response.status()));

        if (response.status() == Status::SEND_PACKS) {
            sendPacket(protocol::ResourcePackStackPacket{});
        } else if (response.status() == Status::COMPLETED) {
            sendPacket(protocol::JigsawStructureDataPacket{});
            sendPacket(protocol::VoxelShapesPacket{});
            sendPacket(protocol::StartGamePacket{});
            sendPacket(protocol::ItemRegistryPacket{});
            state_ = State::SPAWNING;
        }
    }

    void Session::tick(ChunkCache &cache) {
        cache_ = &cache;

        std::vector<RawPacket> packets;
        {
            std::lock_guard lock{mutex_};
            packets.swap(incoming_);
        }

        for (const auto &packet: packets) {
            handlePacket(packet);
        }
    }
} // namespace gc::server
