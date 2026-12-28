#include "Server.hpp"

#include <spdlog/spdlog.h>
#include "game/Farming.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <exception>
#include <format>
#include <numbers>
#include <ranges>
#include <tracy/Tracy.hpp>
#include <utility>
#include <string>
#include "ChunkEncoder.hpp"
#include "Replication.hpp"
#include "entity/Bounds.hpp"
#include "entity/Components.hpp"
#include "game/Chests.hpp"
#include "game/Doors.hpp"
#include "game/Placement.hpp"
#include "protocol/packets/BlockActorDataPacket.hpp"
#include "protocol/packets/BlockEventPacket.hpp"
#include "protocol/packets/DisconnectPacket.hpp"
#include "protocol/packets/ItemActorPackets.hpp"
#include "protocol/packets/LevelEventPacket.hpp"
#include "protocol/packets/LevelSoundPacket.hpp"
#include "protocol/packets/MovePlayerPacket.hpp"
#include "protocol/packets/PlayerListPacket.hpp"
#include "protocol/packets/TextPacket.hpp"
#include "protocol/packets/UpdateBlockPacket.hpp"
#include "world/block/Blocks.hpp"
#include "world/item/Items.hpp"

namespace gc::server {
    namespace {
        constexpr std::size_t MIN_PARALLEL = 4;  // менше не варте передачі в інший потік

        // Клієнт тримає чанки в колі навколо гравця, а не у квадраті. Чанк із кута квадрата він викидає
        // і вдруге сам не попросить, тому сервер мусить рахувати так само
        bool inCircle(int dx, int dz, int radius) {
            return dx * dx + dz * dz <= radius * radius;
        }

        int chunkOf(float coordinate) {
            return static_cast<int>(std::floor(coordinate / 16.f));
        }

        // клієнту не довіряємо: лише блоки поруч із гравцем
        bool inReach(const Session& session, int x, int y, int z) {
            const auto& p = session.position();
            return p && std::abs(x - p->x) <= 8 && std::abs(y - p->y) <= 8 && std::abs(z - p->z) <= 8;
        }

        core::Vec3 spawnPoint(const world::Generator& generator) {
            const auto [x, y, z] = generator.spawn();
            return {static_cast<float>(x), static_cast<float>(y), static_cast<float>(z)};
        }

        protocol::Vec3 centerOf(int x, int y, int z) {
            return {static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f, static_cast<float>(z) + 0.5f};
        }
    }  // namespace

    Server::Server(std::shared_ptr<storage::KeyValueStore> store, std::shared_ptr<const world::Generator> generator,
                   std::uint32_t randomSeed)
        : source_{store, std::move(generator)},
          spawn_{spawnPoint(source_.generator())},
          saver_{store},
          playerStore_{store, spawn_},
          world_{protocol::CHUNK_RADIUS, source_, randomSeed} {}

    void Server::start() {
        thread_ = std::jthread([this](std::stop_token token) { run(token); });
    }

    void Server::stop() {
        thread_.request_stop();
        if (thread_.joinable()) {
            thread_.join();  // поточний тік має закінчитися, інакше він міняв би світ під час запису
        }

        std::lock_guard lock{mutex_};
        background_.wait_for_all();  // запис, що вже почався
        for (const auto& session : sessions_) {
            session->returnItems();  // що було на курсорі, повертається в інвентар
            savePlayer(*session);
        }
        saver_.update(background_, world_.blocks());
        playerStore_.update(background_);
        background_.wait_for_all();
    }

    void Server::tick() {
        ZoneScoped;
        using Clock = std::chrono::steady_clock;

        const auto start = Clock::now();
        tickCount_ += 1;

        std::lock_guard lock{mutex_};
        const auto t0 = Clock::now();

        const auto removed = std::erase_if(sessions_, [this](const auto& session) {
            if (!session->isClosed()) {
                return false;
            }
            if (const auto it = players_.find(session.get()); it != players_.end()) {
                session->returnItems();
                dropItems(*session, it->second);  // що було на курсорі й не влізло
            }
            savePlayer(*session);
            if (const auto it = players_.find(session.get()); it != players_.end()) {
                stopDigging(it->second);  // щоб тріщини не лишилися в інших
                const auto id = world_.registry().get<entity::NetworkActor>(it->second.entity).runtimeId;
                world_.commands().push(game::Despawn{it->second.entity});
                const auto name = std::move(it->second.name);
                const auto storage = it->second.storage;
                players_.erase(it);
                if (storage) {
                    moveLid(*storage, false);
                }
                for (auto& [other, link] : players_) {
                    other->sendPacket(protocol::PlayerListRemovePacket{uuidFor(id)});
                }
                announce("§e" + name + " виходить із гри");
            }
            return true;
        });
        if (removed > 0) {
            spdlog::info("прибрано сесій: {}, лишилось: {}", removed, sessions_.size());
        }

        loader_.collect(world_.blocks());
        if (blocksChanged_) {
            chunkCache_.invalidate();  // щоб нові гравці отримали вже зламаний світ
            blocksChanged_ = false;
        }

        for (const auto& session : sessions_) {
            session->tick(chunkCache_);
            shareStorage(*session);
            if (session->waitsForChunks() && loadSpawn(*session)) {
                session->sendSpawn();
            }
            if (session->isInGame() && !players_.contains(session.get())) {
                const auto& spawn = session->spawn();
                auto& link = players_.emplace(session.get(), PlayerLink{world_.addPlayer({spawn.x, spawn.y, spawn.z})})
                                     .first->second;
                link.chunkX = chunkOf(spawn.x);
                link.chunkZ = chunkOf(spawn.z);
                link.radius = std::min(session->radius(), protocol::CHUNK_RADIUS);

                // новенький і решта додають одне одного в список гравців
                const auto id = world_.registry().get<entity::NetworkActor>(link.entity).runtimeId;
                link.name = session->identity().name;
                for (auto& [other, otherLink] : players_) {
                    if (other == session.get()) {
                        continue;
                    }
                    const auto otherId = world_.registry().get<entity::NetworkActor>(otherLink.entity).runtimeId;
                    other->sendPacket(protocol::PlayerListAddPacket{id, uuidFor(id), link.name});
                    session->sendPacket(protocol::PlayerListAddPacket{otherId, uuidFor(otherId), otherLink.name});
                }
                announce("§e" + link.name + " приєднується до гри");
            }
            if (const auto it = players_.find(session.get()); it != players_.end()) {
                auto& link = it->second;
                if (session->takeRespawnRequest()) {
                    respawnPlayer(*session, link);
                }
                if (!session->isDead()) {
                    movePlayer(*session, link);
                    breakBlocks(*session);
                    digBlocks(*session, link);
                    useBlocks(*session);
                    dropItems(*session, link);
                    pickUpItems(*session, link);
                    updateHealth(*session, link);  // останнім: смерть забирає інвентар
                }
                watchStorage(*session, link);
                sendReady(*session, link);
                relayChat(*session, link);
                if (session->takeStatusRequest()) {
                    sendStatus(*session);
                }
            }
        }
        sendBlockChanges();
        if (tickCount_ % 100 == 0) {  // раз на 5 секунд
            saver_.update(background_, world_.blocks());
            for (const auto& session : players_ | std::views::keys) {
                savePlayer(*session);
            }
            unloadChunks();
            cpu_.update();
        }
        playerStore_.update(background_);
        const auto t1 = Clock::now();

        world_.tick(0.05f);
        const auto t2 = Clock::now();

        // реплікація: світ тільки читається, кожна задача пише у свою сесію
        std::vector<std::pair<Session*, PlayerLink*> > targets;
        targets.reserve(players_.size());
        for (auto& [session, link] : players_) {
            targets.emplace_back(session, &link);
        }
        std::vector<PlayerView> views;
        views.reserve(players_.size());
        for (auto& [session, link] : players_) {
            const auto id = world_.registry().get<entity::NetworkActor>(link.entity).runtimeId;
            const auto& pos = world_.registry().get<entity::Position>(link.entity);
            // мертвого ховаємо, коли анімація падіння скінчилася, а після відродження показуємо наново
            const bool fallen = session->isDead() && tickCount_ >= link.diedAt + 20;
            views.push_back({.id = id,
                             .name = link.name,
                             .position = {.x = pos.x, .y = pos.y, .z = pos.z},
                             .look = session->look(),
                             .mode = session->mode(),
                             .visible = !fallen && tickCount_ != link.respawnedAt});
        }

        const auto replicateOne = [this, &views](const std::pair<Session*, PlayerLink*>& target) {
            replicate(world_.registry(), world_.grid(), world_.registry().get<entity::Position>(target.second->entity),
                      *target.first, target.second->known, tickCount_);

            const auto self = world_.registry().get<entity::NetworkActor>(target.second->entity).runtimeId;
            replicatePlayers(views, self, *target.first, target.second->knownPlayers);
            replicateWaypoints(views, self, *target.first, target.second->waypoints);
        };
        if (targets.size() < MIN_PARALLEL) {
            for (const auto& target : targets) {
                replicateOne(target);
            }
        } else {
            tf::Taskflow flow;
            flow.for_each(targets.begin(), targets.end(), replicateOne);
            executor_.run(flow).get();  // get, а не wait: якщо в задачі був виняток, він вилетить тут
        }
        const auto t3 = Clock::now();

        std::vector<Session*> pending;
        for (const auto& session : sessions_) {
            if (session->hasOutgoing()) {
                pending.push_back(session.get());
            }
        }
        if (pending.size() < MIN_PARALLEL) {
            for (auto* session : pending) {
                session->flush();
            }
        } else {
            tf::Taskflow flow;
            flow.for_each(pending.begin(), pending.end(), [](Session* session) { session->flush(); });
            executor_.run(flow).get();
        }
        const auto t4 = Clock::now();

        const auto ms = [](auto d) { return std::chrono::duration<double, std::milli>(d).count(); };
        const TickTimes times{.start = start,
                              .lock = ms(t0 - start),
                              .sessions = ms(t1 - t0),
                              .world = ms(t2 - t1),
                              .replication = ms(t3 - t2),
                              .network = ms(t4 - t3)};
        if (times.total() > 10) {
            spdlog::warn("повільний тік {:.1f}: lock={:.1f} sessions={:.1f} world={:.1f} repl={:.1f} flush={:.1f}",
                         times.total(), times.lock, times.sessions, times.world, times.replication, times.network);
        }
        tickStats_.add(times);
        FrameMark;
    }

    std::size_t Server::playerCount() {
        std::lock_guard lock{mutex_};
        return players_.size();
    }

    void Server::addSession(std::shared_ptr<Session> session) {
        std::lock_guard lock{mutex_};  // tick() бере той самий замок, тож гра зараз стоїть
        const auto& xuid = session->identity().xuid;
        for (const auto& old : sessions_) {
            if (xuid.empty() || old->identity().xuid != xuid) {
                continue;
            }
            savePlayer(*old);  // щоб нова сесія почала з того, на чому зупинилася стара
            if (!old->isClosed()) {
                spdlog::info("{} заходить удруге, стару сесію відключаємо", old->identity().name);
                old->kick(protocol::DisconnectPacket::OTHER_LOCATION, "З цього акаунта зайшли ще раз");
            }
        }
        session->setPlayer(playerStore_.load(xuid));
        sessions_.push_back(std::move(session));
    }

    void Server::addMod(mod::LoadedMod mod) {
        std::lock_guard lock{mutex_};
        mods_.add(std::move(mod));
    }

    void Server::run(std::stop_token token) {
        constexpr std::chrono::milliseconds TICK_DURATION{50};
        constexpr std::chrono::seconds MAX_LAG{1};
        auto nextTick = std::chrono::steady_clock::now();

        while (!token.stop_requested()) {
            try {
                tick();
            } catch (const std::exception& e) {
                spdlog::critical("тік {} зламався, зупиняю сервер: {}", tickCount_, e.what());
                crashed_ = true;
                core::requestShutdown();  // main збереже світ і завершиться
                return;
            }

            nextTick += TICK_DURATION;
            const auto now = std::chrono::steady_clock::now();
            if (now - nextTick > MAX_LAG) {  // надовго зависли: не наздоганяємо, а йдемо далі звідси
                const std::chrono::duration<double> late = now - nextTick;
                spdlog::warn("сервер відстав на {:.1f} с, пропускаю ці тіки", late.count());
                nextTick = now;
            }
            std::this_thread::sleep_until(nextTick);
        }
    }

    bool Server::loadSpawn(const Session& session) {
        const int cx = chunkOf(session.spawn().x);
        const int cz = chunkOf(session.spawn().z);
        bool ready = true;
        for (int x = cx - protocol::CHUNK_RADIUS; x <= cx + protocol::CHUNK_RADIUS; ++x) {
            for (int z = cz - protocol::CHUNK_RADIUS; z <= cz + protocol::CHUNK_RADIUS; ++z) {
                if (!world_.blocks().chunk(x, z)) {
                    loader_.request(background_, world_.blocks(), x, z);
                    ready = false;  // спитаємо наступного тіка
                }
            }
        }
        return ready;
    }

    void Server::savePlayer(const Session& session) {
        if (!session.identity().xuid.empty()) {
            auto player = session.player();
            if (session.isDead()) {
                player.position = spawn_;  // хто вийшов з екрана смерті, наступного разу з'явиться на спавні
            }
            playerStore_.save(session.identity().xuid, player);
        }
    }

    void Server::movePlayer(Session& session, PlayerLink& link) {
        if (!session.position()) {
            return;  // клієнт ще не надіслав позицію
        }
        const auto to = *session.position();
        const auto from = world_.registry().get<entity::Position>(link.entity);
        if (link.limit.allow(from, {.x = to.x, .y = to.y, .z = to.z})) {
            world_.setPosition(link.entity, {.x = to.x, .y = to.y, .z = to.z});
            streamChunks(session, link, to);
            return;
        }

        const protocol::Vec3 back{.x = from.x, .y = from.y, .z = from.z};
        session.setPosition(back);  // щоб і ламання блоків, і збереження бачили чесну позицію
        if (tickCount_ < link.nextCorrection) {
            return;  // уже повертали, чекаємо, поки клієнт отримає пакет
        }
        link.nextCorrection = tickCount_ + 20;
        spdlog::warn("{} рухається неможливо швидко: ({:.1f} {:.1f} {:.1f}) -> ({:.1f} {:.1f} {:.1f}), повертаємо",
                     link.name, from.x, from.y, from.z, to.x, to.y, to.z);
        const auto& look = session.look();
        session.sendPacket(protocol::MovePlayerPacket{back, look.pitch, look.yaw, look.headYaw});
    }

    void Server::streamChunks(Session& session, PlayerLink& link, const protocol::Vec3& p) {
        constexpr float LIMIT = 30'000'000.f;  // клієнту не довіряємо
        const int radius = session.radius();
        if (radius == 0 || std::abs(p.x) > LIMIT || std::abs(p.z) > LIMIT) {
            return;
        }
        const int cx = chunkOf(p.x);
        const int cz = chunkOf(p.z);
        if (cx == link.chunkX && cz == link.chunkZ && radius == link.radius) {
            return;
        }

        session.sendCenter(static_cast<int>(std::floor(p.x)), static_cast<int>(std::floor(p.y)),
                           static_cast<int>(std::floor(p.z)));
        for (int x = cx - radius; x <= cx + radius; ++x) {
            for (int z = cz - radius; z <= cz + radius; ++z) {
                // лише ті, яких не було в колі навколо старого центру
                if (inCircle(x - cx, z - cz, radius) &&
                    !inCircle(x - link.chunkX, z - link.chunkZ, link.radius)) {
                    link.wanted.emplace_back(x, z);
                }
            }
        }
        // спершу найближчі
        std::ranges::sort(link.wanted, {},
                          [&](const auto& pos) {
                              const int dx = pos.first - cx;
                              const int dz = pos.second - cz;
                              return dx * dx + dz * dz;
                          });
        link.chunkX = cx;
        link.chunkZ = cz;
        link.radius = radius;
    }

    void Server::sendReady(Session& session, PlayerLink& link) {
        const int radius = session.radius();
        int budget = 16;  // чанків на гравця за тік
        std::erase_if(link.wanted, [&](const auto& pos) {
            const auto [x, z] = pos;
            if (!inCircle(x - link.chunkX, z - link.chunkZ, radius)) {
                return true;  // гравець уже пішов далі
            }
            if (!world_.blocks().chunk(x, z)) {
                loader_.request(background_, world_.blocks(), x, z);
                return false;  // ще не готовий, спитаємо наступного тіка
            }
            if (budget == 0) {
                return false;
            }
            --budget;
            session.sendChunk(x, z);
            return true;
        });
    }

    void Server::unloadChunks() {
        // квадрат чанків, який комусь потрібен
        struct Area {
            int x, z, radius;
        };
        std::vector<Area> areas{{0, 0, protocol::CHUNK_RADIUS}};  // спавн завжди завантажений
        for (const auto& session : sessions_) {
            if (const auto it = players_.find(session.get()); it != players_.end()) {
                const auto& link = it->second;
                areas.push_back({link.chunkX, link.chunkZ, link.radius + 2});  // запас на межі
            } else {                                                           // хтось саме заходить сюди
                areas.push_back({chunkOf(session->spawn().x), chunkOf(session->spawn().z), protocol::CHUNK_RADIUS});
            }
        }
        // відсортовано за x, тож для чанка дивимось лише на тих, хто поруч, а не на всіх
        std::ranges::sort(areas, {}, &Area::x);
        const int widest = std::ranges::max(areas, {}, &Area::radius).radius;

        const auto needed = [&](int x, int z) {
            for (auto it = std::ranges::lower_bound(areas, x - widest, {}, &Area::x);
                 it != areas.end() && it->x <= x + widest; ++it) {
                if (std::abs(x - it->x) <= it->radius && std::abs(z - it->z) <= it->radius) {
                    return true;
                }
            }
            return false;
        };
        const auto removed = world_.blocks().unload(needed);
        if (removed > 0) {
            spdlog::info("вивантажено чанків: {}, лишилось: {}", removed, world_.blocks().size());
        }
    }

    void Server::updateHealth(Session& session, PlayerLink& link) {
        constexpr float VOID_Y = -80.f;   // світ закінчується на -64
        constexpr int REGENERATION = 80;  // тіків на пів серця

        const auto moves = session.takeMoves();
        if (session.isCreative()) {
            link.fall = {};  // щоб після /gamemode survival падіння рахувалося з нуля
            return;
        }
        const auto feet = world_.registry().get<entity::Position>(link.entity);
        if (feet.y < VOID_Y) {
            session.hurt(game::MAX_HEALTH);
            killPlayer(session, link, true);
            return;
        }
        int damage = 0;
        for (const auto& move : moves) {  // кожна позиція, бо приземлення могло бути не останнім
            const entity::Position at{.x = move.x, .y = move.y, .z = move.z};
            damage +=
                    link.fall.update(at.y, game::isStanding(world_.blocks(), at), game::isInWater(world_.blocks(), at));
        }
        if (damage > 0) {
            link.hurtAt = tickCount_;
            session.hurt(damage);
            if (session.isDead()) {
                killPlayer(session, link, false);
            } else {
                sendActorEvent(session, link, protocol::ActorEventPacket::Event::HURT);
            }
        }          else if ((tickCount_ - link.hurtAt) % REGENERATION == 0) {
            if (session.hunger().canHeal() && session.health() < game::MAX_HEALTH) {
                session.heal(1);
                session.tire(6.f);  // лікування теж потребує їжі
            } else if (session.hunger().isStarving() && session.health() > 1) {
                session.hurt(1);  // з голоду не помирають, але лишається пів серця
                sendActorEvent(session, link, protocol::ActorEventPacket::Event::HURT);
            }
        }
    }

    void Server::killPlayer(Session& session, PlayerLink& link, bool inVoid) {
        link.diedAt = tickCount_;
        stopDigging(link);
        sendActorEvent(session, link, protocol::ActorEventPacket::Event::DEATH);
        session.sendPacket(
                protocol::DeathInfoPacket{inVoid ? "death.attack.outOfWorld" : "death.attack.fall", link.name});
        announce("§e" + link.name + (inVoid ? " падає за межі світу" : " розбивається об землю"));

        session.dropInventory();
        const auto stacks = session.takeDropped();
        session.sendInventory();
        if (inVoid) {
            return;  // речі зникають разом із гравцем
        }
        const auto feet = world_.registry().get<entity::Position>(link.entity);
        float angle = 0.f;
        for (const auto& stack : stacks) {
            angle += 2.4f;  // радіани: кожен стак летить в інший бік
            world_.commands().push(
                    game::SpawnItem{.position = {.x = feet.x, .y = feet.y + 0.5f, .z = feet.z},
                                    .velocity = {.x = std::cos(angle) * 2.f, .y = 4.f, .z = std::sin(angle) * 2.f},
                                    .item = {.id = stack.id, .count = stack.count, .pickupAfter = 0.5f, .damage = stack.damage}});
        }
    }

    void Server::respawnPlayer(Session& session, PlayerLink& link) {
        auto feet = spawn_;
        const int x = static_cast<int>(std::floor(feet.x));
        const int z = static_cast<int>(std::floor(feet.z));
        const auto blocked = [&](float y) { return world_.blocks().isSolid(x, static_cast<int>(std::floor(y)), z); };
        while (blocked(feet.y) || blocked(feet.y + 1.f)) {
            feet.y += 1.f;  // спавн забудували: з'являємось вище
        }

        world_.setPosition(link.entity, {.x = feet.x, .y = feet.y, .z = feet.z});
        link.fall = {};
        link.respawnedAt = tickCount_;
        streamChunks(session, link, feet);
        session.respawn(feet);
    }

    void Server::sendActorEvent(Session& session, const PlayerLink& link, protocol::ActorEventPacket::Event event) {
        const auto id = world_.registry().get<entity::NetworkActor>(link.entity).runtimeId;
        session.sendPacket(protocol::ActorEventPacket{1, event});  // сам для себе гравець завжди має номер 1
        for (const auto& [other, otherLink] : players_) {
            if (otherLink.knownPlayers.contains(id)) {
                other->sendPacket(protocol::ActorEventPacket{id, event});
            }
        }
    }

    void Server::breakBlocks(Session& session) {
        for (const auto [x, y, z] : session.takeBreaks()) {
            const auto block = world_.blocks().getBlock(x, y, z);
            // той, хто ламає у творчості, частинки вже намалював сам
            if (!inReach(session, x, y, z) || !removeBlock(x, y, z, &session)) {
                // відмова: повертаємо клієнту справжній блок
                session.sendPacket(protocol::UpdateBlockPacket{x, y, z, block});
            }
        }
    }

    bool Server::removeBlock(int x, int y, int z, const Session* except) {
        auto& blocks = world_.blocks();
        const auto removed = blocks.getBlock(x, y, z);
        const auto other = game::otherHalf(blocks, x, y, z);
        const auto* entity = blocks.entity(x, y, z);
        if (entity) {
            for (const auto& stack : world::slotsOf(*entity)) {
                spawnItem(x, y, z, stack);
            }
            game::splitChest(blocks, {x, y, z});
        }
        if (!blocks.setBlock(x, y, z, world::airBlock())) {
            return false;
        }
        sendNearby(x, z,
                   protocol::LevelEventPacket{protocol::LevelEventPacket::BLOCK_DESTROYED, centerOf(x, y, z), removed},
                   except);
        if (other) {
            blocks.setBlock(x, *other, z, world::airBlock());
        }

        // двері без підлоги випадають предметом, хто б її не зламав
        const auto above = blocks.getBlock(x, y + 1, z);
        const auto* block = blocks.types().find(above);
        const bool isDoor =
                block && blocks.types().has<world::Door>(*block) && !blocks.types().isOn(*block, "upper_block_bit");
        if (isDoor || (block && blocks.types().has<world::NeedsGround>(*block))) {
            removeBlock(x, y + 1, z);
            dropLoot(x, y + 1, z, above);
        }
        return true;
    }

    void Server::dropLoot(int x, int y, int z, std::int32_t block, const world::Tool* tool) {
        const auto& types = world_.blocks().types();
        const auto* state = types.find(block);
        const auto* crop = state ? types.get<world::Crop>(*state) : nullptr;
        if (crop) {
            const bool ripe = game::isRipe(*state);
            // у стиглої від 0 до 3 насінин, у молодої завжди одна
            const int seeds = ripe ? std::uniform_int_distribution{0, 3}(world_.random()) : 1;
            spawnItem(x, y, z, {.id = world::itemId(crop->seeds), .count = static_cast<std::uint8_t>(seeds)});
            if (!ripe) {
                return;  // врожаю ще немає
            }
        }
        const auto* item = state ? world::dropOf(types, *state, tool) : nullptr;
        const auto* loot = state ? types.get<world::Loot>(*state) : nullptr;
        // випадає true з імовірністю chance
        std::bernoulli_distribution lucky{loot ? loot->chance : 1.f};
        if (item && lucky(world_.random())) {
            spawnItem(x, y, z, {.id = item->id, .count = 1});
        }
    }

    void Server::spawnItem(int x, int y, int z, const world::ItemStack& stack) {
        if (stack.empty()) {
            return;
        }
        world_.commands().push(game::SpawnItem{.position = {.x = static_cast<float>(x) + 0.5f,
                                                            .y = static_cast<float>(y) + 0.25f,
                                                            .z = static_cast<float>(z) + 0.5f},
                                               .velocity = {.x = 0.f, .y = 2.f, .z = 0.f},  // трохи підскакує
                                               .item = {.id = stack.id, .count = stack.count, .damage = stack.damage}});
    }

    void Server::useBlocks(Session& session) {
        for (const auto& click : session.takeClicks()) {
            const bool known =
                    click.face >= 0 && click.face < 6 && click.slot >= 0 && click.slot < game::Inventory::HOTBAR;
            if (!known || !inReach(session, click.x, click.y, click.z)) {
                continue;
            }
            // спершу взаємодія, і лише якщо її немає, ставимо блок
            if (!openBlock(session, click) && !stripBlock(session, click) && !makePath(session, click) &&
            !tillBlock(session, click) && !plantSeeds(session, click)) {
                placeBlock(session, click);
               }
        }
    }
    bool Server::plantSeeds(Session& session, const protocol::BlockClick& click) {
        const auto* item = world::items().find(session.inventory().at(click.slot).id);
        const auto* seeds = item ? world::items().get<world::Plants>(*item) : nullptr;
        if (!seeds) {
            return false;
        }
        auto& blocks = world_.blocks();
        const auto& types = blocks.types();
        const auto* ground = types.find(blocks.getBlock(click.x, click.y, click.z));
        const int y = click.y + 1;
        // сіють лише згори, на грядку, над якою порожньо
        if (click.face == 1 && ground && types.has<world::Farmland>(*ground) &&
            blocks.getBlock(click.x, y, click.z) == world::airBlock()) {
            const auto crop = types.find(seeds->crop)->hash;  // перший стан: щойно посіяна
            blocks.setBlock(click.x, y, click.z, crop);
            sendNearby(click.x, click.z,
                       protocol::LevelSoundPacket{protocol::LevelSoundPacket::ITEM_USE_ON, centerOf(click.x, y, click.z), crop});
            session.consume(click.slot);
            } else {
                // відмова: клієнт міг уже намалювати паросток
                session.sendPacket(protocol::UpdateBlockPacket{click.x, y, click.z, blocks.getBlock(click.x, y, click.z)});
            }
        if (!session.isCreative()) {
            session.sendInventory();
        }
        return true;
    }
    bool Server::openBlock(Session& session, const protocol::BlockClick& click) {
        auto& blocks = world_.blocks();
        const auto* block = blocks.types().find(blocks.getBlock(click.x, click.y, click.z));
        if (!block) {
            return false;
        }
        const auto* window = blocks.types().get<world::OpensWindow>(*block);
        if (!window && !blocks.types().has<world::Opens>(*block)) {
            return false;
        }
        // навпочіпки з предметом у руці: гравець хоче поставити щось поруч, а не відкрити
        if (session.isSneaking() && !session.inventory().at(click.slot).empty()) {
            return false;
        }
        if (window) {
            if (const auto storage = game::storageAt(blocks, {click.x, click.y, click.z})) {
                session.openStorage(window->type, blocks, *storage);
            } else {
                session.openWindow(window->type, click.x, click.y, click.z);
            }
            return true;
        }
        // далі, від const auto& types, без змін
        const auto& types = blocks.types();
        const bool open = !types.isOn(*block, "open_bit");
        const auto changed = types.with(*block, {{"open_bit", open}});
        if (const auto other = game::otherHalf(blocks, click.x, click.y, click.z)) {
            const auto* half = types.find(blocks.getBlock(click.x, *other, click.z));
            blocks.setBlock(click.x, *other, click.z, types.with(*half, {{"open_bit", open}}));
        }
        blocks.setBlock(click.x, click.y, click.z, changed);

        using Sound = protocol::LevelSoundPacket;
        const auto sound = types.has<world::Door>(*block) ? (open ? Sound::DOOR_OPEN : Sound::DOOR_CLOSE)
                                                          : (open ? Sound::TRAPDOOR_OPEN : Sound::TRAPDOOR_CLOSE);
        sendNearby(click.x, click.z, Sound{sound, centerOf(click.x, click.y, click.z), changed});
        return true;
    }

    void Server::shareStorage(Session& session) {
        for (const auto& [storage, slot] : session.takeStorageChanges()) {
            world_.furnaces().wake(storage.left);  // якщо це піч, вона сама розбереться
            for (const auto& other : players_ | std::views::keys) {
                if (other != &session && other->storage() == storage) {
                    other->sendStorageSlot(slot);
                }
            }
        }
    }

    void Server::watchStorage(Session& session, PlayerLink& link) {
        // скриню зламали, вона зрослася з новою половиною або гравець відійшов
        if (const auto storage = session.storage(); storage && (game::storageAt(world_.blocks(), storage->left) != storage ||
                                                          !inReach(session, storage->left.x, storage->left.y, storage->left.z))) {
            session.closeStorage();
        }
        session.updateFurnace();
        const auto now = session.storage();
        if (now == link.storage) {
            return;
        }
        const auto before = std::exchange(link.storage, now);
        if (before) {
            moveLid(*before, false);
        }
        if (now) {
            moveLid(*now, true);
        }
    }

    void Server::moveLid(const game::Storage& storage, bool open) {
        const auto viewers =
                std::ranges::count_if(players_, [&storage](const auto& player) { return player.second.storage == storage; });
        if (viewers != (open ? 1 : 0)) {
            return;  // відкриває перший, закриває останній
        }
        using Sound = protocol::LevelSoundPacket;
        const auto move = [&](const BlockPos& at, bool withSound) {
            const auto* entity = world_.blocks().entity(at.x, at.y, at.z);
            if (!entity || !std::holds_alternative<world::Container>(*entity)) {
                return false;  // цю половину зламали або це піч: у неї кришки немає
            }
            sendNearby(at.x, at.z, protocol::BlockEventPacket{at.x, at.y, at.z, open});
            if (withSound) {
                sendNearby(at.x, at.z,
                           Sound{open ? Sound::CHEST_OPEN : Sound::CHEST_CLOSE, centerOf(at.x, at.y, at.z),
                                 world_.blocks().getBlock(at.x, at.y, at.z)});
            }
            return true;
        };
        const bool sounded = move(storage.left, true);
        if (storage.right) {
            move(*storage.right, !sounded);  // кришок дві, а звук один
        }
    }

    void Server::placeBlock(Session& session, const protocol::BlockClick& click) {
        // сусід із кожного боку: низ, верх, північ, південь, захід, схід
        static constexpr BlockPos SIDES[]{{0, -1, 0}, {0, 1, 0}, {0, 0, -1}, {0, 0, 1}, {-1, 0, 0}, {1, 0, 0}};

        const auto item = world::items().blockOf(session.inventory().at(click.slot).id);
        if (item == 0) {
            return;
        }
        auto& blocks = world_.blocks();
        const auto& types = blocks.types();
        // клік по траві ставить блок на її місце, а не поруч
        const auto* clicked = types.find(blocks.getBlock(click.x, click.y, click.z));
        const bool overGrass =
                clicked && types.has<world::Replaceable>(*clicked) && types.has<world::NeedsGround>(*clicked);
        // до повітря й води не чіпляють
        const bool attached = overGrass || !game::isReplaceable(blocks, click.x, click.y, click.z);
        const auto side = overGrass ? BlockPos{0, 0, 0} : SIDES[click.face];
        const int x = click.x + side.x;
        const int y = click.y + side.y;
        const int z = click.z + side.z;

        const auto* block = types.find(item);
        const bool isDoor = block && types.has<world::Door>(*block);

        bool placed = false;
        if (isDoor) {
            placed = (overGrass || click.face == 1) && attached &&
                     game::placeDoor(blocks, x, y, z, *block, session.look().yaw);
        } else if (attached && game::isReplaceable(blocks, x, y, z) &&
                   !entity::isOccupied(world_.registry(), x, y, z)) {  // там ніхто не стоїть
            const game::Placement how{.face = click.face, .upperHalf = click.upperHalf, .yaw = session.look().yaw};
            placed = blocks.setBlock(x, y, z, game::placedState(types, item, how));
            if (placed && !session.isSneaking()) {  // навпочіпки скрині лишаються окремими
                game::joinChest(blocks, {x, y, z});
            }
        }

        if (placed) {
            session.consume(click.slot);
        } else {
            // відмова: повертаємо клієнту справжні блоки
            session.sendPacket(protocol::UpdateBlockPacket{x, y, z, blocks.getBlock(x, y, z)});
            if (isDoor) {
                session.sendPacket(protocol::UpdateBlockPacket{x, y + 1, z, blocks.getBlock(x, y + 1, z)});
            }
        }
        if (!session.isCreative()) {
            session.sendInventory();  // клієнт теж відняв предмет: звіряємось
        }
    }

    bool Server::stripBlock(Session& session, const protocol::BlockClick& click) {
        const auto* tool = session.heldTool();
        if (!tool || tool->kind != world::ToolKind::AXE) {
            return false;
        }
        auto& blocks = world_.blocks();
        const auto& types = blocks.types();
        const auto* block = types.find(blocks.getBlock(click.x, click.y, click.z));
        if (!block || !types.has<world::Pillar>(*block)) {
            return false;  // не колода
        }
        // minecraft:oak_log -> minecraft:stripped_oak_log
        std::string name{types.get<world::BlockType>(*block)->name};
        name.insert(name.find(':') + 1, "stripped_");
        const auto* stripped = types.find(name);
        if (!stripped) {
            return false;  // уже обтесана
        }
        changeBlock(session, click, types.sameState(*block, *stripped));
        return true;
    }
    bool Server::makePath(Session& session, const protocol::BlockClick& click) {
        const auto* tool = session.heldTool();
        if (!tool || tool->kind != world::ToolKind::SHOVEL) {
            return false;
        }
        const auto& blocks = world_.blocks();
        const auto block = blocks.getBlock(click.x, click.y, click.z);
        if (block != world::blocks::GRASS.hash && block != world::blocks::DIRT.hash) {
            return false;
        }
        // не знизу і лише якщо зверху нічого не стоїть
        if (click.face == 0 || blocks.getBlock(click.x, click.y + 1, click.z) != world::airBlock()) {
            return false;
        }
        changeBlock(session, click, blocks.types().find("minecraft:grass_path")->hash);
        return true;
    }

    bool Server::tillBlock(Session &session, const protocol::BlockClick &click) {
        const auto* tool = session.heldTool();
        if (!tool || tool->kind != world::ToolKind::HOE) {
            return false;
        }
        const auto& blocks = world_.blocks();

        const auto& types = blocks.types();
        const auto* block = types.find(blocks.getBlock(click.x, click.y, click.z));
        if (!block) {
            return false;
        }
        const auto name = types.get<world::BlockType>(*block)->name;
        const bool coarse = name == "minecraft:coarse_dirt";
        if (!coarse && name != "minecraft:dirt" && name != "minecraft:grass_block" && name != "minecraft:grass_path") {
            return false;
        }
        // не знизу і лише якщо зверху нічого не стоїть
        if (click.face == 0 || blocks.getBlock(click.x, click.y + 1, click.z) != world::airBlock()) {
            return false;
        }
        changeBlock(session, click, types.find(coarse ? "minecraft:dirt" : "minecraft:farmland")->hash);
        return true;
    }

    void Server::changeBlock(Session& session, const protocol::BlockClick& click, std::int32_t block) {
        world_.blocks().setBlock(click.x, click.y, click.z, block);
        sendNearby(click.x, click.z,
                   protocol::LevelSoundPacket{protocol::LevelSoundPacket::ITEM_USE_ON,
                                              centerOf(click.x, click.y, click.z), block});
        session.wearHeld();
    }

    void Server::digBlocks(Session& session, PlayerLink& link) {
        using protocol::BlockAction;
        for (const auto& action : session.takeBlockActions()) {
            if (session.isCreative()) {
                continue;  // творчість ламає одразу, через breakBlocks
            }
            const bool same = link.digging && link.digging->x == action.x && link.digging->y == action.y &&
                              link.digging->z == action.z;
            if ((action.action == BlockAction::START || action.action == BlockAction::CONTINUE) && !same) {
                startDigging(session, link, action);
            } else if (action.action == BlockAction::ABORT && same) {

                stopDigging(link);
            } else if (action.action == BlockAction::DESTROY) {
                finishDigging(session, link, action);
            }
        }

        if (!link.digging) {
            return;
        }
        const auto d = *link.digging;
        if (session.isCreative() || !inReach(session, d.x, d.y, d.z)) {
            stopDigging(link);
            return;
        }
        sendNearby(d.x, d.z,
                   protocol::LevelEventPacket{protocol::LevelEventPacket::DIG_PARTICLES + d.face,
                                              centerOf(d.x, d.y, d.z), d.block});
    }

    void Server::startDigging(const Session& session, PlayerLink& link, const protocol::BlockAction& target) {
        stopDigging(link);
        if (!inReach(session, target.x, target.y, target.z) || target.face < 0 || target.face > 5) {
            return;
        }
        const auto hash = world_.blocks().getBlock(target.x, target.y, target.z);
        const auto& types = world_.blocks().types();
        const auto* block = types.find(hash);
        const auto* mineable = block ? types.get<world::Mineable>(*block) : nullptr;
        if (!mineable) {
            return;  // повітря, вода, бедрок
        }
        const int ticks = game::digTicks(*mineable, session.heldTool());
        link.digging = game::Digging{.x = target.x,
                                     .y = target.y,
                                     .z = target.z,
                                     .face = target.face,
                                     .block = hash,
                                     .started = tickCount_,
                                     .ticks = ticks};
        sendNearby(target.x, target.z,
                   protocol::LevelEventPacket{
                           protocol::LevelEventPacket::START_CRACKS,
                           {static_cast<float>(target.x), static_cast<float>(target.y), static_cast<float>(target.z)},
                           65535 / std::max(ticks, 1)});
    }

    void Server::stopDigging(PlayerLink& link) {
        if (!link.digging) {
            return;
        }
        const auto d = *link.digging;
        link.digging.reset();
        sendNearby(
                d.x, d.z,
                protocol::LevelEventPacket{protocol::LevelEventPacket::STOP_CRACKS,
                                           {static_cast<float>(d.x), static_cast<float>(d.y), static_cast<float>(d.z)},
                                           0});
    }

    void Server::finishDigging(Session& session, PlayerLink& link, const protocol::BlockAction& target) {
        constexpr std::uint64_t TOLERANCE = 4;  // пакети приходять нерівно, пробачаємо 0.2 с
        const auto [x, y, z] = BlockPos{target.x, target.y, target.z};
        const auto hash = world_.blocks().getBlock(x, y, z);
        const auto& d = link.digging;
        const bool ready = d && d->x == x && d->y == y && d->z == z && d->block == hash && inReach(session, x, y, z) &&
                           tickCount_ + TOLERANCE >= d->started + static_cast<std::uint64_t>(d->ticks);
        const bool wears = ready && d->ticks > 0;
        stopDigging(link);
        if (!ready || !removeBlock(x, y, z)) {
            session.sendPacket(protocol::UpdateBlockPacket{x, y, z, hash});  // зарано: повертаємо блок
            return;
        }
        dropLoot(x, y, z, hash, session.heldTool());
        session.tire(0.005f);
        if (wears) {
            session.wearHeld();
        }
    }

    void Server::sendBlockChanges() {
        const auto changes = world_.blocks().takeChanges();
        if (changes.empty()) {
            return;
        }
        blocksChanged_ = true;  // кеш чанків скинемо на початку наступного тіка
        for (const auto& session : sessions_) {
            if (session->radius() == 0) {
                continue;  // ще не отримав жодного чанка
            }
            // коло чанків, які має цей клієнт
            int cx = chunkOf(session->spawn().x);
            int cz = chunkOf(session->spawn().z);
            int radius = protocol::CHUNK_RADIUS;
            if (const auto it = players_.find(session.get()); it != players_.end()) {
                cx = it->second.chunkX;
                cz = it->second.chunkZ;
                radius = it->second.radius;
            }
            for (const auto& [x, y, z, block] : changes) {
                if (!inCircle((x >> 4) - cx, (z >> 4) - cz, radius)) {
                    continue;  // далеко, цього чанка в нього немає
                }
                session->sendPacket(protocol::UpdateBlockPacket{x, y, z, block});
                if (const auto* entity = world_.blocks().entity(x, y, z)) {
                    session->sendPacket(protocol::BlockActorDataPacket{nameOf(*entity), x, y, z, pairFor(*entity, x, z)});
                }
            }
        }
    }

    void Server::dropItems(Session& session, const PlayerLink& link) {
        constexpr float SPEED = 8.f;  // блоків за секунду
        constexpr float RADIANS = std::numbers::pi_v<float> / 180.f;
        const auto feet = world_.registry().get<entity::Position>(link.entity);
        const float pitch = session.look().pitch * RADIANS;
        const float yaw = session.look().yaw * RADIANS;

        for (const auto& stack : session.takeDropped()) {
            world_.commands().push(game::SpawnItem{
                    .position = {.x = feet.x, .y = feet.y + 1.4f, .z = feet.z},  // трохи нижче очей
                    .velocity = {.x = -std::sin(yaw) * std::cos(pitch) * SPEED,
                                 .y = -std::sin(pitch) * SPEED,
                                 .z = std::cos(yaw) * std::cos(pitch) * SPEED},
                    .item = {.id = stack.id, .count = stack.count, .pickupAfter = 2.f, .damage = stack.damage},  // щоб не повернулося одразу
            });
        }
    }

    void Server::pickUpItems(Session& session, PlayerLink& link) {
        const auto& registry = world_.registry();
        const auto feet = registry.get<entity::Position>(link.entity);
        const auto playerId = registry.get<entity::NetworkActor>(link.entity).runtimeId;
        bool changed = false;

        world_.grid().query(feet.x, feet.z, 2.f, [&](entt::entity e) {
            const auto* found = registry.try_get<entity::DroppedItem>(e);
            if (!found || found->count == 0 || found->age < found->pickupAfter) {
                return;
            }
            const auto p = registry.get<entity::Position>(e);
            if (std::abs(p.x - feet.x) > 1.4f || std::abs(p.z - feet.z) > 1.4f || p.y < feet.y - 0.7f ||
                p.y > feet.y + 2.3f) {
                return;  // не дотягнутися
            }
            const auto item = *found;  // копія: removeItem обнулить кількість
            const int left = session.collect(item.id, item.count, item.damage);
            if (left == item.count) {
                return;  // інвентар повний
            }
            changed = true;
            world_.removeItem(e);
            if (left > 0) {
                world_.commands().push(
                        game::SpawnItem{.position = p,
                                        .velocity = {},
                                        .item = {.id = item.id, .count = static_cast<std::uint8_t>(left), .damage = item.damage}});
            }
            const auto itemId = registry.get<entity::NetworkActor>(e).runtimeId;
            for (auto& [other, otherLink] : players_) {
                if (otherLink.known.contains(itemId)) {
                    // сам для себе гравець завжди має номер 1
                    other->sendPacket(protocol::TakeItemActorPacket{itemId, other == &session ? 1 : playerId});
                }
            }
        });
        if (changed) {
            session.sendInventory();
        }
    }

    void Server::relayChat(Session& session, const PlayerLink& link) {
        for (const auto& message : session.takeChat()) {
            spdlog::info("чат <{}> {}", link.name, message);
            for (const auto& other : players_ | std::views::keys) {
                other->sendPacket(protocol::TextPacket{link.name, message});
            }
        }
    }

    void Server::announce(const std::string& message) {
        for (const auto& session : players_ | std::views::keys) {
            session->sendPacket(protocol::SystemTextPacket{message});
        }
    }

    void Server::sendStatus(Session& session) const {
        const auto now = std::chrono::steady_clock::now();
        const auto minutes = std::chrono::duration_cast<std::chrono::minutes>(now - startedAt_).count();
        const auto ticks = tickStats_.summary();
        const auto worstAgo = std::chrono::duration_cast<std::chrono::seconds>(now - ticks.worst.start).count();
        const auto usage = core::processUsage();
        const auto megabytes = [](std::uint64_t bytes) { return bytes / (1024 * 1024); };
        const auto parts = [](const TickTimes& t) {
            return std::format("гравці {:.2f}, світ {:.2f}, видимість {:.2f}, мережа {:.2f}, замок {:.2f}", t.sessions,
                               t.world, t.replication, t.network, t.lock);
        };
        const auto& registry = world_.registry();

        std::string text = std::format("§eСервер працює {} год {} хв§r\n", minutes / 60, minutes % 60);
        text += std::format("TPS: {:.1f} із 20\n", ticks.perSecond);
        text += std::format("Тік: {:.2f} мс у середньому, p99 {:.2f}, межа 50\n", ticks.average.total(), ticks.p99);
        text += std::format("§7  {}§r\n", parts(ticks.average));
        text += std::format("Найгірший за хвилину: {:.2f} мс, {} с тому\n", ticks.worst.total(), worstAgo);
        text += std::format("§7  {}§r\n", parts(ticks.worst));
        text += std::format("Процесор: {:.1f}%\n", cpu_.load());
        text += std::format("ОЗП: {} МБ, найбільше було {} МБ\n", megabytes(usage.memory), megabytes(usage.peakMemory));
        text += std::format("Чанків: {}, ще вантажиться {}\n", world_.blocks().size(), loader_.pending());
        text += std::format("Гравців: {}, мобів: {}, предметів на землі: {}", players_.size(),
                            registry.view<const entity::Wander>().size(),
                            registry.view<const entity::DroppedItem>().size());
        session.sendPacket(protocol::SystemTextPacket{text});
    }

    void Server::sendNearby(int x, int z, const protocol::OutboundPacket& packet, const Session* except) {
        constexpr int CHUNKS = 4;  // далі ефектів однаково не видно
        for (const auto& [session, link] : players_) {
            if (session != except && std::abs((x >> 4) - link.chunkX) <= CHUNKS &&
                std::abs((z >> 4) - link.chunkZ) <= CHUNKS) {
                session->sendPacket(packet);
            }
        }
    }
}  // namespace gc::server
