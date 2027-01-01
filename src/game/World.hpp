#pragma once

#include <algorithm>
#include <cstdint>
#include <entt/entity/registry.hpp>
#include <random>
#include <vector>
#include "BlockEvents.hpp"
#include "CommandBuffer.hpp"
#include "entity/SpatialGrid.hpp"
#include "world/BlockStorage.hpp"
#include "Furnaces.hpp"
#include "MapPainter.hpp"
#include "Maps.hpp"
#include "Water.hpp"
#include "WorldTime.hpp"
#include "Spawner.hpp"
#include "Combat.hpp"


namespace gc::game {
    class World {
    public:
        explicit World(int radius, const world::ChunkSource& source = world::ChunkSource{},
                       std::uint32_t randomSeed = 1);

        world::BlockStorage& blocks() {
            return blocks_;
        }
        const world::BlockStorage& blocks() const {
            return blocks_;
        }
        const entt::registry& registry() const {
            return registry_;
        }
        const entity::SpatialGrid& grid() const {
            return grid_;
        }
        CommandBuffer& commands() {
            return commands_;
        }
        // що сталося з блоками: правила дописують, Server забирає й показує гравцям
        std::vector<BlockEvent>& events() {
            return events_;
        }
        // кого вдарили й хто загинув за останній тік
        std::vector<MobEvent>& mobEvents() {
            return mobEvents_;
        }
        // кого з гравців ударили моби за останній тік
        std::vector<PlayerHit>& playerHits() {
            return playerHits_;
        }
        // чи можна на цього гравця полювати
        void setPrey(entt::entity e, bool prey);
        int ticks() const {
            return ticks_;
        }

        std::mt19937& random() {
            return random_;
        }
        Furnaces& furnaces() {
            return furnaces_;
        }
        Maps& maps() {
            return maps_;
        }
        MapPainter& mapPainter() {
            return mapPainter_;
        }
        // котра година, у тіках від створення світу
        std::int64_t time() const {
            return time_;
        }
        void setTime(std::int64_t time) {
            time_ = std::clamp(time, std::int64_t{0}, MAX_TIME);
        }
        // чи запалюється портал у рамці будь-якої форми
        bool anyPortalShape() const {
            return anyPortalShape_;
        }
        void setAnyPortalShape(bool allowed) {
            anyPortalShape_ = allowed;
        }
        const Water& water() const {
            return water_;
        }
        entt::entity addPlayer(entity::Position position);
        void setPosition(entt::entity e, entity::Position position) {
            registry_.replace<entity::Position>(e, position);
        }
        void spawnMobs(int count);
        void removeItem(entt::entity e);

        void tick(float dt);

    private:
        void applyCommands();
        void mergeItems();
        Furnaces furnaces_;
        Spawner spawner_;
        Water water_;
        std::vector<MobEvent> mobEvents_;
        std::vector<PlayerHit> playerHits_;
        Maps maps_;
        MapPainter mapPainter_;
        world::ChunkSource source_;
        world::BlockStorage blocks_;
        entt::registry registry_;
        entity::SpatialGrid grid_;
        CommandBuffer commands_;
        std::vector<BlockEvent> events_;
        std::uint64_t nextId_ = 2;  // 1: кожен гравець для самого себе
        int ticks_ = 0;
        std::int64_t time_ = 0;
        bool anyPortalShape_ = false;
        std::mt19937 random_;  // для випадкових тіків блоків
    };
}  // namespace gc::game
