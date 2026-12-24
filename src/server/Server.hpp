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

#include "world/ChunkLoader.hpp"

namespace gc::server {

    struct PlayerLink {
        entt::entity entity;
        std::unordered_set<std::uint64_t> known;
        std::vector<std::pair<int, int>> wanted; // ще не надіслані чанки
        int chunkX = 0;  // чанк, навколо якого клієнт має чанки
        int chunkZ = 0;
        int radius = protocol::CHUNK_RADIUS;  // радіус чанків, які клієнт має
        std::unordered_set<std::uint64_t> knownPlayers;
    };


    class Server {
    public:
        void addSession(std::shared_ptr<Session> session);
        void spawnMobs(int count) { world_.spawnMobs(count); }
        void start();
        void stop();
        void tick();

    private:
        std::unordered_set<std::uint64_t> known;
        void run(std::stop_token token);
        std::unordered_map<Session*, PlayerLink> players_;
        void streamChunks(Session& session, PlayerLink& link, const protocol::Vec3& position);
        void sendReady(Session& session, PlayerLink& link);
        void relayChat(Session& session, const PlayerLink& link);
        void breakBlocks(Session& session);
        void placeBlocks(Session& session);
        void sendBlockChanges();
        void unloadChunks();
        std::uint64_t tickCount_ = 0;
        bool blocksChanged_ = false;
        std::mutex mutex_;
        std::vector<std::shared_ptr<Session>> sessions_;
        // останнім: знищується першим і чекає потік, поки mutex_ і sessions_ ще живі
        TickStats tickStats_;
        world::ChunkLoader loader_;
        tf::Executor executor_; 
        tf::Executor background_{2};
        game::World world_{protocol::CHUNK_RADIUS};
        ChunkCache chunkCache_{world_.blocks()};
        std::jthread thread_;
    };

}  // namespace gc::server
