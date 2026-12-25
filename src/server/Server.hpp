#pragma once
#include <unordered_set>
#include <cstdint>
#include <memory>
#include <mutex>
#include <stop_token>
#include <thread>
#include <vector>
#include <taskflow/taskflow.hpp>
#include <taskflow/algorithm/for_each.hpp>
#include "game/World.hpp"
#include "Session.hpp"
#include "TickStats.hpp"
#include <unordered_map>
#include "storage/MemoryStore.hpp"
#include "world/ChunkLoader.hpp"
#include "world/ChunkSaver.hpp"
#include "PlayerStore.hpp"
#include "game/Digging.hpp"
#include "game/MovementLimit.hpp"


namespace gc::server {

    struct PlayerLink {
        entt::entity entity;
        std::unordered_map<std::uint64_t, std::uint64_t> known;  // id сутності -> тік, коли бачили востаннє
        std::vector<std::pair<int, int>> wanted; // ще не надіслані чанки
        int chunkX = 0;  // чанк, навколо якого клієнт має чанки
        int chunkZ = 0;
        int radius = protocol::CHUNK_RADIUS;  // радіус чанків, які клієнт має
        std::unordered_set<std::uint64_t> knownPlayers;
        std::string name;
        game::MovementLimit limit;
        std::uint64_t nextCorrection = 0;  // тік, з якого знову можна повертати гравця
        std::optional<game::Digging> digging;
    };


    class Server {
    public:
        // без аргументу світ живе лише в пам'яті
        explicit Server(std::shared_ptr<storage::KeyValueStore> store = std::make_shared<storage::MemoryStore>());
        void addSession(std::shared_ptr<Session> session);
        void spawnMobs(int count) { world_.spawnMobs(count); }
        void start();
        void stop();
        void tick();
        void digBlocks(Session& session, PlayerLink& link);
        void startDigging(const Session& session, PlayerLink& link, const protocol::BlockAction& target);
        void stopDigging(PlayerLink& link);
        void finishDigging(Session& session, PlayerLink& link, const protocol::BlockAction& target);
        void sendNearby(int x, int z, const protocol::OutboundPacket& packet, const Session* except = nullptr);

    private:
        void pickUpItems(Session& session, PlayerLink& link);
        void movePlayer(Session& session, PlayerLink& link);
        void run(std::stop_token token);
        std::unordered_map<Session*, PlayerLink> players_;
        void streamChunks(Session& session, PlayerLink& link, const protocol::Vec3& position);
        void sendReady(Session& session, PlayerLink& link);
        void relayChat(Session& session, const PlayerLink& link);
        void announce(const std::string& message);
        void breakBlocks(Session& session);
        void placeBlocks(Session& session);
        void dropItems(Session& session, const PlayerLink& link);
        void sendBlockChanges();
        void unloadChunks();
        bool loadSpawn(const Session& session);
        void savePlayer(const Session& session);
        std::uint64_t tickCount_ = 0;
        bool blocksChanged_ = false;
        std::mutex mutex_;
        std::vector<std::shared_ptr<Session>> sessions_;
        // останнім: знищується першим і чекає потік, поки mutex_ і sessions_ ще живі
        TickStats tickStats_;
        world::ChunkSource source_;
        world::ChunkLoader loader_{source_};
        world::ChunkSaver saver_;
        PlayerStore playerStore_;
        tf::Executor executor_; 
        tf::Executor background_{2};
        game::World world_{protocol::CHUNK_RADIUS, source_};
        ChunkCache chunkCache_{world_.blocks()};
        std::jthread thread_;
    };

}  // namespace gc::server
