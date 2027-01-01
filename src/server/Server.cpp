#include "Server.hpp"

#include <spdlog/spdlog.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <exception>
#include <format>
#include <numbers>
#include <random>
#include <ranges>
#include <tracy/Tracy.hpp>
#include <utility>
#include <string>
#include <string_view>
#include "world/item/Recipes.hpp"
#include <variant>
#include "ChunkEncoder.hpp"
#include "Replication.hpp"
#include "commands/Commands.hpp"
#include "entity/Components.hpp"
#include "game/BlockBreak.hpp"
#include "game/BlockUse.hpp"
#include "game/Containers.hpp"
#include "protocol/packets/MobPackets.hpp"
#include "game/Farming.hpp"
#include "game/Frames.hpp"
#include "protocol/packets/AvailableCommandsPacket.hpp"
#include "protocol/packets/BlockActorDataPacket.hpp"
#include "protocol/packets/BlockEventPacket.hpp"
#include "protocol/packets/ClientboundMapItemDataPacket.hpp"
#include "protocol/packets/DisconnectPacket.hpp"
#include "protocol/packets/ItemActorPackets.hpp"
#include "protocol/packets/LevelEventPacket.hpp"
#include "protocol/packets/LevelSoundPacket.hpp"
#include "protocol/packets/MovePlayerPacket.hpp"
#include "protocol/packets/PlaySoundPacket.hpp"
#include "protocol/packets/PlayerListPacket.hpp"
#include "protocol/packets/SetTimePacket.hpp"
#include "protocol/packets/TextPacket.hpp"
#include "protocol/packets/UpdateBlockPacket.hpp"
#include "world/block/Blocks.hpp"
#include "world/item/Items.hpp"

namespace gc::server {
    namespace {
        constexpr std::uint64_t TIME_SYNC = 200; // раз на стільки тіків нагадуємо клієнтам, котра година
        constexpr std::size_t MIN_PARALLEL = 4; // менше не варте передачі в інший потік

        // Клієнт тримає чанки в колі навколо гравця, а не у квадраті. Чанк із кута квадрата він викидає
        // і вдруге сам не попросить, тому сервер мусить рахувати так само
        bool inCircle(int dx, int dz, int radius) {
            return dx * dx + dz * dz <= radius * radius;
        }

        int chunkOf(float coordinate) {
            return static_cast<int>(std::floor(coordinate / 16.f));
        }

        // клієнту не довіряємо: лише блоки поруч із гравцем
        bool inReach(const Session &session, int x, int y, int z) {
            const auto &p = session.position();
            return p && std::abs(x - p->x) <= 8 && std::abs(y - p->y) <= 8 && std::abs(z - p->z) <= 8;
        }

        core::Vec3 spawnPoint(const world::Generator &generator) {
            const auto [x, y, z] = generator.spawn();
            return {static_cast<float>(x), static_cast<float>(y), static_cast<float>(z)};
        }

        protocol::Vec3 centerOf(int x, int y, int z) {
            return {static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f, static_cast<float>(z) + 0.5f};
        }

        std::string_view soundName(game::Sound sound) {
            using Packet = protocol::LevelSoundPacket;
            switch (sound) {
                case game::Sound::DOOR_OPEN:
                    return Packet::DOOR_OPEN;
                case game::Sound::DOOR_CLOSE:
                    return Packet::DOOR_CLOSE;
                case game::Sound::TRAPDOOR_OPEN:
                    return Packet::TRAPDOOR_OPEN;
                case game::Sound::TRAPDOOR_CLOSE:
                    return Packet::TRAPDOOR_CLOSE;
                case game::Sound::GATE_OPEN:
                    return Packet::GATE_OPEN;
                case game::Sound::GATE_CLOSE:
                    return Packet::GATE_CLOSE;
                case game::Sound::ITEM_USED:
                    return Packet::ITEM_USE_ON;
                case game::Sound::BUCKET_FILL:
                    return Packet::BUCKET_FILL;
                case game::Sound::BUCKET_EMPTY:
                    return Packet::BUCKET_EMPTY;
                case game::Sound::IGNITE:
                    return Packet::IGNITE;
            }
            return {};
        }
    } // namespace

    Server::Server(std::shared_ptr<storage::KeyValueStore> store, std::shared_ptr<const world::Generator> generator,
                   std::uint32_t randomSeed)
        : store_{store},
          source_{store, std::move(generator)},
          spawn_{spawnPoint(source_.generator())},
          saver_{store},
          playerStore_{store, spawn_},
          levelStore_{store},
          mapStore_{store},
          world_{protocol::CHUNK_RADIUS, source_, randomSeed} {
        world::creativeMenu();
        world::recipes();
        world_.setTime(levelStore_.load().time);
        world_.maps().setSource([this](std::int64_t id) { return mapStore_.load(id); });
        addCommands(commands_, *this);
    }

    void Server::start() {
        thread_ = std::jthread([this](std::stop_token token) { run(token); });
    }

    void Server::stop() {
        thread_.request_stop();
        if (thread_.joinable()) {
            thread_.join(); // поточний тік має закінчитися, інакше він міняв би світ під час запису
        }

        std::lock_guard lock{mutex_};
        background_.wait_for_all(); // запис, що вже почався
        for (const auto &session: sessions_) {
            session->player().inventory().returnItems(); // що було на курсорі, повертається в інвентар
            savePlayer(*session);
        }
        saver_.update(background_, world_.blocks());
        playerStore_.update(background_);
        levelStore_.save(background_, {.time = world_.time()});
        mapStore_.update(background_, world_.maps());
        background_.wait_for_all();
    }

    void Server::tick() {
        ZoneScoped;
        using Clock = std::chrono::steady_clock;

        const auto start = Clock::now();
        tickCount_ += 1;

        std::lock_guard lock{mutex_};
        const auto t0 = Clock::now();

        const auto removed = std::erase_if(sessions_, [this](const auto &session) {
            if (!session->isClosed()) {
                return false;
            }
            if (const auto it = players_.find(session.get()); it != players_.end()) {
                session->player().inventory().returnItems();
                dropItems(*session, it->second); // що було на курсорі й не влізло
            }
            savePlayer(*session);
            if (const auto it = players_.find(session.get()); it != players_.end()) {
                stopDigging(*session); // щоб тріщини не лишилися в інших
                const auto id = world_.registry().get<entity::NetworkActor>(it->second.entity).runtimeId;
                world_.commands().push(game::Despawn{it->second.entity});
                const auto name = std::move(it->second.name);
                const auto container = it->second.container;
                players_.erase(it);
                if (container) {
                    moveLid(*container, false);
                }
                for (auto &[other, link]: players_) {
                    other->sendPacket(protocol::PlayerListRemovePacket{uuidFor(id)});
                }
                mods_.onLeave(*session);
                announce("§e" + name + " виходить із гри");
            }
            return true;
        });
        if (removed > 0) {
            spdlog::info("прибрано сесій: {}, лишилось: {}", removed, sessions_.size());
        }

        const auto loadStart = Clock::now();
        loader_.collect(world_.blocks());
        const auto loadEnd = Clock::now();
        if (blocksChanged_) {
            chunkCache_.invalidate(); // щоб нові гравці отримали вже зламаний світ
            blocksChanged_ = false;
        }

        for (const auto &session: sessions_) {
            session->setWorldTime(world_.time());
            session->tick(chunkCache_);
            shareContainer(*session);
            if (session->waitsForChunks() && loadSpawn(*session)) {
                session->sendSpawn();
            }
            if (session->isInGame() && !players_.contains(session.get())) {
                const auto &spawn = session->spawn();
                auto &link = players_.emplace(session.get(), PlayerLink{world_.addPlayer({spawn.x, spawn.y, spawn.z})})
                        .first->second;
                link.chunkX = chunkOf(spawn.x);
                link.chunkZ = chunkOf(spawn.z);
                link.radius = std::min(session->radius(), protocol::CHUNK_RADIUS);

                // новенький і решта додають одне одного в список гравців
                const auto id = world_.registry().get<entity::NetworkActor>(link.entity).runtimeId;
                link.name = session->identity().name;
                for (auto &[other, otherLink]: players_) {
                    if (other == session.get()) {
                        continue;
                    }
                    const auto otherId = world_.registry().get<entity::NetworkActor>(otherLink.entity).runtimeId;
                    other->sendPacket(protocol::PlayerListAddPacket{id, uuidFor(id), link.name});
                    session->sendPacket(protocol::PlayerListAddPacket{otherId, uuidFor(otherId), otherLink.name});
                }
                session->sendPacket(protocol::SetTimePacket{world_.time()}); // поки вантажилися чанки, час ішов
                session->sendPacket(protocol::AvailableCommandsPacket{commands_.all()});
                mods_.onJoin(*session);
                announce("§e" + link.name + " приєднується до гри");
            }
            if (const auto it = players_.find(session.get()); it != players_.end()) {
                auto &link = it->second;
                if (session->takeRespawnRequest() && link.respawnAsked == 0) {
                    link.respawnAsked = tickCount_;
                }
                if (link.respawnAsked != 0) {
                    respawnPlayer(*session, link);
                }
                updateSleep(*session, link);
                if (!session->player().isDead()) {
                    movePlayer(*session, link);
                    breakBlocks(*session);
                    digBlocks(*session);
                    useBlocks(*session);
                    useMap(*session, link);
                    attackMobs(*session, link);
                    dropItems(*session, link);

                    skipNight();
                    pickUpItems(*session, link);
                    updateHealth(*session, link); // останнім: смерть забирає інвентар
                }
                session->showHealth(); // хоч би хто його змінив
                world_.setPrey(link.entity, !session->player().isCreative() && !session->player().isDead());
                watchContainer(*session, link);
                sendReady(*session, link);
                relayChat(*session, link);
                runCommands(*session, link);
                if (const auto page = session->takeStatusRequest()) {
                    sendStatus(*session, *page);
                }
            }
        }
        sendMaps();
        sendEvents();
        sendBlockChanges();
        if (tickCount_ % TIME_SYNC == 0) {
            sendTime();
        }
        const auto t1 = Clock::now();

        world_.tick(0.05f);
        sendMobEvents();
        hurtPlayers();
        mods_.onTick(sessions_);
        const auto t2 = Clock::now();

        // реплікація: світ тільки читається, кожна задача пише у свою сесію
        std::vector<std::pair<Session *, PlayerLink *> > targets;
        targets.reserve(players_.size());
        for (auto &[session, link]: players_) {
            targets.emplace_back(session, &link);
        }
        std::vector<PlayerView> views;
        views.reserve(players_.size());
        for (auto &[session, link]: players_) {
            const auto id = world_.registry().get<entity::NetworkActor>(link.entity).runtimeId;
            const auto &pos = world_.registry().get<entity::Position>(link.entity);
            // мертвого ховаємо, коли анімація падіння скінчилася, а після відродження показуємо наново
            const bool fallen = session->player().isDead() && tickCount_ >= link.diedAt + 20;
            views.push_back({
                .id = id,
                .name = link.name,
                .position = {.x = pos.x, .y = pos.y, .z = pos.z},
                .look = session->player().look(),
                .mode = session->player().mode(),
                .visible = !fallen && tickCount_ != link.respawnedAt,
.bed = link.bed
            });
        }

        const auto visible = visibleIds(views);

        const auto replicateOne = [this, &views, &visible](const std::pair<Session *, PlayerLink *> &target) {
            replicate(world_.registry(), world_.grid(), world_.registry().get<entity::Position>(target.second->entity),
                      *target.first, target.second->known, tickCount_);

            const auto self = world_.registry().get<entity::NetworkActor>(target.second->entity).runtimeId;
            replicatePlayers(views, self, *target.first, target.second->knownPlayers);
            replicateWaypoints(views, visible, self, *target.first, target.second->waypoints);
        };
        if (targets.size() < MIN_PARALLEL) {
            for (const auto &target: targets) {
                replicateOne(target);
            }
        } else {
            tf::Taskflow flow;
            flow.for_each(targets.begin(), targets.end(), replicateOne);
            executor_.run(flow).get(); // get, а не wait: якщо в задачі був виняток, він вилетить тут
        }
        const auto t3 = Clock::now();

        std::vector<Session *> pending;
        for (const auto &session: sessions_) {
            if (session->hasOutgoing()) {
                pending.push_back(session.get());
            }
        }
        if (pending.size() < MIN_PARALLEL) {
            for (auto *session: pending) {
                session->flush();
            }
        } else {
            tf::Taskflow flow;
            flow.for_each(pending.begin(), pending.end(), [](Session *session) { session->flush(); });
            executor_.run(flow).get();
        }
        const auto t4 = Clock::now();

        // Запис останнім: за замірами поруч із ним тік часом завмирав на 4-5 мс, а коли запис у кінці, то ні.
        // Причину не доведено. Тут гравці вже отримали свої пакети, а до наступного тіка ще є час
        if (tickCount_ % 100 == 0) {
            // раз на 5 секунд
            unloadChunks();
            cpu_.update();
            background_.silent_async([this] { threads_.update(); }); // опитати всі потоки довго, тому не в тіку
            for (const auto &session: players_ | std::views::keys) {
                savePlayer(*session);
            }
            saver_.update(background_, world_.blocks());
            levelStore_.save(background_, {.time = world_.time()});
            mapStore_.update(background_, world_.maps());
        }
        playerStore_.update(background_);
        const auto t5 = Clock::now();

        const auto ms = [](auto d) { return std::chrono::duration<double, std::milli>(d).count(); };
        const TickTimes times{
            .start = start,
            .lock = ms(t0 - start),
            .sessions = ms(t1 - t0),
            .world = ms(t2 - t1),
            .replication = ms(t3 - t2),
            .network = ms(t4 - t3),
            .saving = ms(t5 - t4),
            .loading = ms(loadEnd - loadStart)
        };
        if (times.total() > 10) {
            spdlog::warn("повільний тік {:.1f}: lock={:.1f} sessions={:.1f} world={:.1f} repl={:.1f} flush={:.1f} запис={:.1f}",
                         times.total(), times.lock, times.sessions, times.world, times.replication, times.network,
                         times.saving);
        }
        tickStats_.add(times);
        FrameMark;
    }

    std::size_t Server::playerCount() {
        std::lock_guard lock{mutex_};
        return players_.size();
    }

    void Server::addSession(std::shared_ptr<Session> session) {
        std::lock_guard lock{mutex_}; // tick() бере той самий замок, тож гра зараз стоїть
        const auto &xuid = session->identity().xuid;
        for (const auto &old: sessions_) {
            if (xuid.empty() || old->identity().xuid != xuid) {
                continue;
            }
            savePlayer(*old); // щоб нова сесія почала з того, на чому зупинилася стара
            if (!old->isClosed()) {
                spdlog::info("{} заходить удруге, стару сесію відключаємо", old->identity().name);
                old->kick(protocol::DisconnectPacket::OTHER_LOCATION, "З цього акаунта зайшли ще раз");
            }
        }
        // стару сесію з цього ж акаунта вже закрито, тож місця вона не займає
        const auto online = std::ranges::count_if(sessions_, [](const auto &other) { return !other->isClosed(); });
        if (static_cast<std::size_t>(online) >= maxPlayers_) {
            session->refuse();
        }
        session->setPlayer(playerStore_.load(xuid));
        sessions_.push_back(std::move(session));
    }

    void Server::addMod(mod::LoadedMod mod) {
        std::lock_guard lock{mutex_};
        mods_.add(std::move(mod));
    }

    void Server::run(std::stop_token token) {
        core::nameThread("tick");
        core::raisePriority();
        constexpr std::chrono::milliseconds TICK_DURATION{50};
        constexpr std::chrono::seconds MAX_LAG{1};
        auto nextTick = std::chrono::steady_clock::now();

        while (!token.stop_requested()) {
            try {
                tick();
            } catch (const std::exception &e) {
                spdlog::critical("тік {} зламався, зупиняю сервер: {}", tickCount_, e.what());
                crashed_ = true;
                core::requestShutdown(); // main збереже світ і завершиться
                return;
            }

            nextTick += TICK_DURATION;
            const auto now = std::chrono::steady_clock::now();
            if (now - nextTick > MAX_LAG) {
                // надовго зависли: не наздоганяємо, а йдемо далі звідси
                const std::chrono::duration<double> late = now - nextTick;
                spdlog::warn("сервер відстав на {:.1f} с, пропускаю ці тіки", late.count());
                nextTick = now;
            }
            std::this_thread::sleep_until(nextTick);
        }
    }

    bool Server::loadSpawn(const Session &session) {
        const int cx = chunkOf(session.spawn().x);
        const int cz = chunkOf(session.spawn().z);
        bool ready = true;
        for (int x = cx - protocol::CHUNK_RADIUS; x <= cx + protocol::CHUNK_RADIUS; ++x) {
            for (int z = cz - protocol::CHUNK_RADIUS; z <= cz + protocol::CHUNK_RADIUS; ++z) {
                if (!world_.blocks().chunk(x, z)) {
                    loader_.request(background_, world_.blocks(), x, z);
                    ready = false; // спитаємо наступного тіка
                }
            }
        }
        return ready;
    }

    void Server::savePlayer(const Session &session) {
        if (!session.identity().xuid.empty()) {
            auto player = session.savedPlayer();
            if (session.player().isDead()) {
                // хто вийшов з екрана смерті, наступного разу з'явиться на своєму ліжку або на спавні
                const auto& home = player.spawnpoint;
                player.position = home ? centerOf(home->x, home->y, home->z) : spawn_;
                player.position.y += home ? 0.1f : 0.f; // ліжко трохи вище за половину блока
            }
            playerStore_.save(session.identity().xuid, player);
        }
    }

    void Server::movePlayer(Session &session, PlayerLink &link) {
        if (!session.position()) {
            return; // клієнт ще не надіслав позицію
        }
        const auto to = *session.position();
        const auto from = world_.registry().get<entity::Position>(link.entity);
        if (link.limit.allow(from, {.x = to.x, .y = to.y, .z = to.z})) {
            world_.setPosition(link.entity, {.x = to.x, .y = to.y, .z = to.z});
            streamChunks(session, link, to);
            return;
        }

        const protocol::Vec3 back{.x = from.x, .y = from.y, .z = from.z};
        session.setPosition(back); // щоб і ламання блоків, і збереження бачили чесну позицію
        if (tickCount_ < link.nextCorrection) {
            return; // уже повертали, чекаємо, поки клієнт отримає пакет
        }
        link.nextCorrection = tickCount_ + 20;
        spdlog::warn("{} рухається неможливо швидко: ({:.1f} {:.1f} {:.1f}) -> ({:.1f} {:.1f} {:.1f}), повертаємо",
                     link.name, from.x, from.y, from.z, to.x, to.y, to.z);
        const auto &look = session.player().look();
        session.sendPacket(protocol::MovePlayerPacket{back, look.pitch, look.yaw, look.headYaw});
    }

    void Server::streamChunks(Session &session, PlayerLink &link, const protocol::Vec3 &p) {
        constexpr float LIMIT = 30'000'000.f; // клієнту не довіряємо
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
                          [&](const auto &pos) {
                              const int dx = pos.first - cx;
                              const int dz = pos.second - cz;
                              return dx * dx + dz * dz;
                          });
        link.chunkX = cx;
        link.chunkZ = cz;
        link.radius = radius;
    }

    void Server::sendReady(Session &session, PlayerLink &link) {
        const int radius = session.radius();
        int budget = 16; // чанків на гравця за тік
        std::erase_if(link.wanted, [&](const auto &pos) {
            const auto [x, z] = pos;
            if (!inCircle(x - link.chunkX, z - link.chunkZ, radius)) {
                return true; // гравець уже пішов далі
            }
            if (!world_.blocks().chunk(x, z)) {
                loader_.request(background_, world_.blocks(), x, z);
                return false; // ще не готовий, спитаємо наступного тіка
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
        std::vector<Area> areas{{0, 0, protocol::CHUNK_RADIUS}}; // спавн завжди завантажений
        for (const auto &session: sessions_) {
            if (const auto it = players_.find(session.get()); it != players_.end()) {
                const auto &link = it->second;
                areas.push_back({link.chunkX, link.chunkZ, link.radius + 2}); // запас на межі
            } else {
                // хтось саме заходить сюди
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
        auto removed = world_.blocks().unload(needed);
        if (!removed.empty()) {
            spdlog::info("вивантажено чанків: {}, лишилось: {}", removed.size(), world_.blocks().size());
            // shared_ptr, бо задача має копіюватися, а вийняті з мапи чанки цього не вміють
            const auto chunks = std::make_shared<decltype(removed)>(std::move(removed));
            background_.silent_async([chunks] { chunks->clear(); });
        }
    }

    void Server::updateHealth(Session &session, PlayerLink &link) {
        constexpr float VOID_Y = -80.f; // світ закінчується на -64
        constexpr int REGENERATION = 80; // тіків на пів серця

        auto &player = session.player();
        const auto moves = session.takeMoves();
        if (player.isCreative()) {
            player.fall() = {}; // щоб після /gamemode survival падіння рахувалося з нуля
            return;
        }
        const auto feet = world_.registry().get<entity::Position>(link.entity);
        if (feet.y < VOID_Y) {
            player.hurt(game::MAX_HEALTH);
            killPlayer(session, link, DeathCause::OUT_OF_WORLD);
            return;
        }
        int damage = 0;
        for (const auto &move: moves) {
            // кожна позиція, бо приземлення могло бути не останнім
            const entity::Position at{.x = move.x, .y = move.y, .z = move.z};
            const float height =
                    player.fall().update(at.y, game::isStanding(world_.blocks(), at),
                                         game::isInWater(world_.blocks(), at));
            damage += game::fallDamage(height);
            game::trampleFarmland(world_, at, height);
        }
        if (damage > 0) {
            link.hurtAt = tickCount_;
            player.hurt(damage);
            if (player.isDead()) {
                killPlayer(session, link, DeathCause::FALL);
            } else {
                sendActorEvent(session, link, protocol::ActorEventPacket::Event::HURT);
            }
        } else if ((tickCount_ - link.hurtAt) % REGENERATION == 0) {
            if (player.hunger().canHeal() && player.health() < game::MAX_HEALTH) {
                player.heal(1);
                player.tire(6.f); // лікування теж потребує їжі
            } else if (player.hunger().isStarving() && player.health() > 1) {
                player.hurt(1); // з голоду не помирають, але лишається пів серця
                sendActorEvent(session, link, protocol::ActorEventPacket::Event::HURT);
            }
        }
    }

    void Server::killPlayer(Session &session, PlayerLink &link, DeathCause cause) {
        link.diedAt = tickCount_;
        stopDigging(session);
        sendActorEvent(session, link, protocol::ActorEventPacket::Event::DEATH);
        switch (cause) {
            case DeathCause::FALL:
                session.sendPacket(protocol::DeathInfoPacket{"death.attack.fall", link.name});
                announce("§e" + link.name + " розбивається об землю");
                break;
            case DeathCause::OUT_OF_WORLD:
                session.sendPacket(protocol::DeathInfoPacket{"death.attack.outOfWorld", link.name});
                announce("§e" + link.name + " падає за межі світу");
                break;
            case DeathCause::ZOMBIE:
                session.sendPacket(protocol::DeathInfoPacket{"death.attack.mob", link.name, "%entity.zombie.name"});
                announce("§e" + link.name + " гине від рук зомбі");
                break;
        }
        session.player().inventory().dropAll();
        const auto stacks = session.player().inventory().takeDropped();
        session.sendInventory();
        if (cause == DeathCause::OUT_OF_WORLD) {
            return; // речі зникають разом із гравцем
        }
        const auto feet = world_.registry().get<entity::Position>(link.entity);
        float angle = 0.f;
        for (const auto &stack: stacks) {
            angle += 2.4f; // радіани: кожен стак летить в інший бік
            world_.commands().push(
                game::SpawnItem{
                    .position = {.x = feet.x, .y = feet.y + 0.5f, .z = feet.z},
                    .velocity = {.x = std::cos(angle) * 2.f, .y = 4.f, .z = std::sin(angle) * 2.f},
                    .item = {
                        .id = stack.id, .count = stack.count, .pickupAfter = 0.5f, .damage = stack.damage,
                        .map = stack.map
                    }
                });
        }
    }

    void Server::respawnPlayer(Session &session, PlayerLink &link) {
        const auto point = respawnPoint(session, link);
        if (!point) {
            return; // чанк із ліжком ще вантажиться: спробуємо наступного тіка
        }
        link.respawnAsked = 0;
        auto feet = *point;
        const int x = static_cast<int>(std::floor(feet.x));
        const int z = static_cast<int>(std::floor(feet.z));
        const auto blocked = [&](float y) { return world_.blocks().isSolid(x, static_cast<int>(std::floor(y)), z); };
        while (blocked(feet.y) || blocked(feet.y + 1.f)) {
            feet.y += 1.f; // спавн забудували: з'являємось вище
        }

        world_.setPosition(link.entity, {.x = feet.x, .y = feet.y, .z = feet.z});
        link.respawnedAt = tickCount_;
        streamChunks(session, link, feet);
        session.respawn(feet);
    }

    void Server::sendActorEvent(Session &session, const PlayerLink &link, protocol::ActorEventPacket::Event event) {
        session.showHealth(); // клієнт має знати здоров'я ще до анімації
        const auto id = world_.registry().get<entity::NetworkActor>(link.entity).runtimeId;
        session.sendPacket(protocol::ActorEventPacket{1, event}); // сам для себе гравець завжди має номер 1
        for (const auto &[other, otherLink]: players_) {
            if (otherLink.knownPlayers.contains(id)) {
                other->sendPacket(protocol::ActorEventPacket{id, event});
            }
        }
    }

    void Server::breakBlocks(Session &session) {
        for (const auto at: session.takeBreaks()) {
            const bool reachable = inReach(session, at.x, at.y, at.z);
            const bool emptied = reachable && game::emptyFrame(world_, at, false); // перший удар лише вибиває предмет
            if (!reachable || emptied || !game::removeBlock(world_, at)) {
                sendBlock(session, at); // відмова: повертаємо клієнту справжній блок
            }
            sendEvents(&session); // той, хто ламає у творчості, частинки вже намалював сам
        }
    }

    void Server::useBlocks(Session &session) {
        for (const auto &click: session.takeClicks()) {
            const bool known =
                    click.face >= 0 && click.face < 6 && click.slot >= 0 && click.slot < game::Inventory::HOTBAR;
            if (known && inReach(session, click.x, click.y, click.z)) {
                useBlock(session, click);
            }
        }
    }

    void Server::useBlock(Session &session, const protocol::BlockClick &click) {
        using enum game::UseResult;
        const BlockPos at{click.x, click.y, click.z};
        const auto &stack = session.player().inventory().at(click.slot);
        const auto [result, restore, newItem] = game::useBlock(world_, {
                                                                   .at = at,
                                                                   .face = click.face,
                                                                   .upperHalf = click.upperHalf,
                                                                   .item = stack.empty() ? std::int16_t{0} : stack.id,
                                                                   .damage = stack.damage,
                                                                   .map = stack.map,
                                                                   .tool = session.player().heldTool(),
                                                                   .yaw = session.player().look().yaw,
                                                                   .sneaking = session.player().isSneaking(),
                                                                   .repeated = click.repeated
                                                               });
        sendEvents();
        for (const auto &pos: restore) {
            sendBlock(session, pos);
        }
        if (result == WINDOW) {
            openWindow(session, at);
        } else if (result == BED) {
            goToBed(session, at);
        } else if (result == TOOL_WORN) {
            if (session.player().wearHeld()) {
                session.sendInventory();
            }
        } else if (result == ITEM_SPENT) {
            session.player().consume(click.slot);
        } else if (result == ITEM_SWAPPED) {
            session.player().replaceOne(click.slot, newItem);
            session.sendInventory(); // і у творчості: клієнт міг намалювати інше відро
        }
        if ((result == ITEM_SPENT || result == REFUSED) && !session.player().isCreative()) {
            session.sendInventory(); // клієнт теж відняв предмет: звіряємось
        }
    }

    void Server::openWindow(Session &session, const BlockPos &at) {
        auto &blocks = world_.blocks();
        const auto *block = blocks.types().find(blocks.getBlock(at.x, at.y, at.z));
        const auto *window = block ? blocks.types().get<world::OpensWindow>(*block) : nullptr;
        if (!window) {
            return;
        }
        if (const auto container = game::containerAt(blocks, at)) {
            session.openContainer(window->type, blocks, *container);
        } else {
            session.openWindow(window->type, at.x, at.y, at.z);
        }
    }

    void Server::shareContainer(Session &session) {
        for (const auto &[container, slot]: session.takeContainerChanges()) {
            if (game::isEnderChest(world_.blocks(), container.left)) {
                continue; // решта глядачів бачить у ній свої предмети
            }
            world_.furnaces().wake(container.left); // якщо це піч, вона сама розбереться
            for (const auto &other: players_ | std::views::keys) {
                if (other != &session && other->container() == container) {
                    other->sendContainerSlot(slot);
                }
            }
        }
    }

    void Server::watchContainer(Session &session, PlayerLink &link) {
        // скриню зламали, вона зрослася з новою половиною або гравець відійшов
        const auto open = session.container();
        if (open && (game::containerAt(world_.blocks(), open->left) != open ||
                     !inReach(session, open->left.x, open->left.y, open->left.z))) {
            session.closeContainer();
        }
        session.updateFurnace();
        const auto now = session.container();
        if (now == link.container) {
            return;
        }
        const auto before = std::exchange(link.container, now);
        if (before) {
            moveLid(*before, false);
        }
        if (now) {
            moveLid(*now, true);
        }
    }

    void Server::moveLid(const game::ContainerBlocks &container, bool open) {
        const auto viewers =
                std::ranges::count_if(
                    players_, [&](const auto &player) { return player.second.container == container; });
        if (viewers != (open ? 1 : 0)) {
            return; // відкриває перший, закриває останній
        }
        using Sound = protocol::LevelSoundPacket;
        const auto move = [&](const BlockPos &at, bool withSound) {
            const auto *entity = world_.blocks().entity(at.x, at.y, at.z);
            if (!entity || std::holds_alternative<world::Furnace>(*entity)) {
                return false; // цю половину зламали або це піч: у неї кришки немає
            }
            const bool ender = std::holds_alternative<world::EnderChest>(*entity);
            sendNearby(at.x, at.z, protocol::BlockEventPacket{at.x, at.y, at.z, open});
            if (withSound) {
                const auto sound = ender
                                       ? (open ? Sound::ENDER_CHEST_OPEN : Sound::ENDER_CHEST_CLOSE)
                                       : (open ? Sound::CHEST_OPEN : Sound::CHEST_CLOSE);
                sendNearby(at.x, at.z,
                           Sound{
                               sound, centerOf(at.x, at.y, at.z),
                               world_.blocks().getBlock(at.x, at.y, at.z)
                           });
            }
            return true;
        };
        const bool sounded = move(container.left, true);
        if (container.right) {
            move(*container.right, !sounded); // кришок дві, а звук один
        }
    }

    void Server::digBlocks(Session &session) {
        auto &digging = session.player().digging();
        using protocol::BlockAction;
        for (const auto &action: session.takeBlockActions()) {
            if (action.action == BlockAction::START && inReach(session, action.x, action.y, action.z) &&
                game::emptyFrame(world_, {action.x, action.y, action.z}, !session.player().isCreative())) {
                continue; // удар вибив предмет із рамки
            }
            if (session.player().isCreative()) {
                continue; // творчість ламає одразу, через breakBlocks
            }
            const bool same = digging && digging->x == action.x && digging->y == action.y &&
                              digging->z == action.z;
            if ((action.action == BlockAction::START || action.action == BlockAction::CONTINUE) && !same) {
                startDigging(session, action);
            } else if (action.action == BlockAction::ABORT && same) {
                stopDigging(session);
            } else if (action.action == BlockAction::DESTROY) {
                finishDigging(session, action);
            }
        }

        if (!digging) {
            return;
        }
        const auto d = *digging;
        if (session.player().isCreative() || !inReach(session, d.x, d.y, d.z)) {
            stopDigging(session);
            return;
        }
        sendNearby(d.x, d.z,
                   protocol::LevelEventPacket{
                       protocol::LevelEventPacket::DIG_PARTICLES + d.face,
                       centerOf(d.x, d.y, d.z), d.block
                   });
    }

    void Server::startDigging(Session &session, const protocol::BlockAction &target) {
        stopDigging(session);
        if (!inReach(session, target.x, target.y, target.z) || target.face < 0 || target.face > 5) {
            return;
        }
        auto &digging = session.player().digging();
        digging = game::startDigging(world_.blocks(), {target.x, target.y, target.z}, target.face,
                                     session.player().heldTool(), tickCount_);
        if (!digging) {
            return;
        }
        sendNearby(target.x, target.z,
                   protocol::LevelEventPacket{
                       protocol::LevelEventPacket::START_CRACKS,
                       {static_cast<float>(target.x), static_cast<float>(target.y), static_cast<float>(target.z)},
                       65535 / std::max(digging->ticks, 1)
                   });
    }

    void Server::stopDigging(Session &session) {
        auto &digging = session.player().digging();
        if (!digging) {
            return;
        }
        const auto d = *digging;
        digging.reset();
        sendNearby(
            d.x, d.z,
            protocol::LevelEventPacket{
                protocol::LevelEventPacket::STOP_CRACKS,
                {static_cast<float>(d.x), static_cast<float>(d.y), static_cast<float>(d.z)},
                0
            });
    }

    void Server::finishDigging(Session &session, const protocol::BlockAction &target) {
        const BlockPos at{target.x, target.y, target.z};
        const auto block = world_.blocks().getBlock(at.x, at.y, at.z);
        const auto &d = session.player().digging();
        const bool ready = d && d->x == at.x && d->y == at.y && d->z == at.z && inReach(session, at.x, at.y, at.z) &&
                           game::isDug(world_.blocks(), *d, tickCount_);
        const bool wears = ready && d->ticks > 0;
        stopDigging(session);
        if (!ready || !game::removeBlock(world_, at)) {
            sendBlock(session, at); // зарано: повертаємо блок
            return;
        }
        sendEvents();
        game::dropLoot(world_, at, block, session.player().heldTool());
        session.player().tire(0.005f);
        if (wears && session.player().wearHeld()) {
            session.sendInventory();
        }
    }

    void Server::sendBlockChanges() {
        const auto changes = world_.blocks().takeChanges();
        if (changes.empty()) {
            return;
        }
        blocksChanged_ = true; // кеш чанків скинемо на початку наступного тіка
        for (const auto &session: sessions_) {
            if (session->radius() == 0) {
                continue; // ще не отримав жодного чанка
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
            for (const auto &[x, y, z, block, layer]: changes) {
                if (!inCircle((x >> 4) - cx, (z >> 4) - cz, radius)) {
                    continue; // далеко, цього чанка в нього немає
                }
                session->sendPacket(protocol::UpdateBlockPacket{x, y, z, block, layer});
                const auto *entity = layer == 0 ? world_.blocks().entity(x, y, z) : nullptr;
                if (entity) {
                    session->sendPacket(protocol::BlockActorDataPacket{
                        nameOf(*entity), x, y, z, pairFor(*entity, x, z),
                        framedIn(*entity), textOf(*entity)
                    });
                }
            }
        }
    }

        void Server::attackMobs(Session& session, const PlayerLink& link) {
        constexpr float REACH = 6.f;  // з запасом: поки пакет ішов, моб відійшов
        const auto& registry = world_.registry();
        const auto feet = registry.get<entity::Position>(link.entity);
        auto& player = session.player();

        for (const auto id : session.takeAttacks()) {
            world_.grid().query(feet.x, feet.z, REACH, [&](entt::entity e) {
                const auto* health = registry.try_get<entity::Health>(e);
                if (!health || health->points <= 0 || health->immune > 0 ||
                    registry.get<entity::NetworkActor>(e).runtimeId != id) {
                    return;
                }
                const auto at = registry.get<entity::Position>(e);
                if (std::hypot(at.x - feet.x, at.y - feet.y, at.z - feet.z) > REACH) {
                    return;
                }
                const auto held = player.held().id;
                world_.commands().push(
                        game::HurtMob{.target = e, .damage = world::items().attackDamage(held), .from = feet, .attacker = link.entity});
                player.tire(0.1f);

                if (world::items().durabilityOf(held) == 0 || !player.wearHeld()) {
                    return;  // рукою або у творчості нічого не зношується
                }
                if (player.heldTool()) {
                    player.wearHeld();  // інструмент від бійки зношується вдвічі швидше за меч
                }
                session.sendInventory();
            });
        }
    }

    void Server::sendMobEvents() {
        using Event = protocol::ActorEventPacket::Event;
        using Kind = game::MobEvent::Kind;
        for (const auto &[id, kind]: std::exchange(world_.mobEvents(), {})) {
            for (const auto &[session, link]: players_) {
                if (!link.known.contains(id)) {
                    continue;
                }
                if (kind == Kind::IGNITED || kind == Kind::EXTINGUISHED) {
                    session->sendPacket(protocol::ActorFirePacket{id, kind == Kind::IGNITED});
                } else {
                    const auto event = kind == Kind::DIED   ? Event::DEATH
                                       : kind == Kind::HURT ? Event::HURT
                                                            : Event::ATTACK;
                    session->sendPacket(protocol::ActorEventPacket{id, event});
                }
            }
        }
    }

    void Server::hurtPlayers() {
        constexpr std::uint64_t IMMUNE_TICKS = 10; // як у мобів: пів секунди після удару
        constexpr float PUSH = 0.4f; // блоків за тік
        for (const auto &hit: std::exchange(world_.playerHits(), {})) {
            const auto it = std::ranges::find_if(players_, [&](const auto &entry) {
                return entry.second.entity == hit.target;
            });
            if (it == players_.end()) {
                continue;
            }
            auto &[session, link] = *it;
            auto &player = session->player();
            if (player.isDead() || player.isCreative() || tickCount_ < link.hurtAt + IMMUNE_TICKS) {
                continue;
            }
            link.hurtAt = tickCount_;
            player.hurt(hit.damage);
            player.tire(0.1f);
            if (player.isDead()) {
                killPlayer(*session, link, DeathCause::ZOMBIE);
                continue;
            }
            sendActorEvent(*session, link, protocol::ActorEventPacket::Event::HURT);
            const auto feet = world_.registry().get<entity::Position>(link.entity);
            const float dx = feet.x - hit.from.x;
            const float dz = feet.z - hit.from.z;
            if (const float distance = std::hypot(dx, dz); distance > 0.01f) {
                session->sendPacket(protocol::PushPlayerPacket{{dx / distance * PUSH, PUSH, dz / distance * PUSH}});
            }
        }
    }

    void Server::dropItems(Session &session, const PlayerLink &link) {
        constexpr float SPEED = 8.f; // блоків за секунду
        constexpr float RADIANS = std::numbers::pi_v<float> / 180.f;
        const auto feet = world_.registry().get<entity::Position>(link.entity);
        const float pitch = session.player().look().pitch * RADIANS;
        const float yaw = session.player().look().yaw * RADIANS;

        for (const auto &stack: session.player().inventory().takeDropped()) {
            world_.commands().push(game::SpawnItem{
                .position = {.x = feet.x, .y = feet.y + 1.4f, .z = feet.z}, // трохи нижче очей
                .velocity = {
                    .x = -std::sin(yaw) * std::cos(pitch) * SPEED,
                    .y = -std::sin(pitch) * SPEED,
                    .z = std::cos(yaw) * std::cos(pitch) * SPEED
                },
                .item = {
                    .id = stack.id, .count = stack.count, .pickupAfter = 2.f, .damage = stack.damage, .map = stack.map
                }, // щоб не повернулося одразу
            });
        }
    }

    void Server::pickUpItems(Session &session, PlayerLink &link) {
        const auto &registry = world_.registry();
        const auto feet = registry.get<entity::Position>(link.entity);
        const auto playerId = registry.get<entity::NetworkActor>(link.entity).runtimeId;
        bool changed = false;

        world_.grid().query(feet.x, feet.z, 2.f, [&](entt::entity e) {
            const auto *found = registry.try_get<entity::DroppedItem>(e);
            if (!found || found->count == 0 || found->age < found->pickupAfter) {
                return;
            }
            const auto p = registry.get<entity::Position>(e);
            if (std::abs(p.x - feet.x) > 1.4f || std::abs(p.z - feet.z) > 1.4f || p.y < feet.y - 0.7f ||
                p.y > feet.y + 2.3f) {
                return; // не дотягнутися
            }
            const auto item = *found; // копія: removeItem обнулить кількість
            const int left = session.player().inventory().add(item.id, item.count, item.damage, item.map);
            if (left == item.count) {
                return; // інвентар повний
            }
            changed = true;
            world_.removeItem(e);
            if (left > 0) {
                world_.commands().push(
                    game::SpawnItem{
                        .position = p,
                        .velocity = {},
                        .item = {
                            .id = item.id, .count = static_cast<std::uint8_t>(left), .damage = item.damage,
                            .map = item.map
                        }
                    });
            }
            const auto itemId = registry.get<entity::NetworkActor>(e).runtimeId;
            for (auto &[other, otherLink]: players_) {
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

    void Server::relayChat(Session &session, const PlayerLink &link) {
        for (const auto &message: session.takeChat()) {
            spdlog::info("чат <{}> {}", link.name, message);
            if (!mods_.onChat(session, message)) {
                continue;
            }
            for (const auto &other: players_ | std::views::keys) {
                other->sendPacket(protocol::TextPacket{link.name, message});
            }
        }
    }

    void Server::runCommands(Session &session, const PlayerLink &link) {
        mod::ModPlayer player{
            session, world_.maps(), world_.registry().get<entity::NetworkActor>(link.entity).runtimeId
        };
        const command::Source source{
            .entity = link.entity,
            .reply = [&session](std::string_view text) { session.sendPacket(protocol::SystemTextPacket{text}); }
        };
        for (const auto &line: session.takeCommands()) {
            if (!commands_.run(source, line) && !mods_.runCommand(player, line)) {
                session.sendPacket(protocol::SystemTextPacket{"§cНевідома команда /" + line});
            }
        }
    }

    void Server::useMap(Session &session, const PlayerLink &link) {
        static const auto EMPTY = world::itemId("minecraft:empty_map");
        static const auto FILLED = world::itemId("minecraft:filled_map");

        const bool clicked = session.takeAirClick();
        const auto &position = world_.registry().get<entity::Position>(link.entity);
        const int x = static_cast<int>(std::floor(position.x));
        const int z = static_cast<int>(std::floor(position.z));

        auto &player = session.player();
        if (clicked && !player.held().empty() && player.held().id == EMPTY) {
            const auto map = game::MapPainter::create(world_.maps(), x, z, world_.random());
            if (player.isCreative()) {
                player.inventory().add(FILLED, 1, 0, map); // порожня лишається в руці
            } else {
                player.inventory().replaceOne(player.heldSlot(), FILLED, map);
            }
            session.sendInventory();
        }
        if (player.held().map != 0) {
            world_.mapPainter().paint(world_.blocks(), world_.maps(), player.held().map, x, z, tickCount_);
        }
    }

    void Server::sendMaps() {
        const auto changed = world_.maps().takeChanges();
        const auto tiles = world_.maps().takeTiles();
        for (auto &[session, link]: players_) {
            const auto send = [&](std::int64_t map) {
                if (const auto *pixels = world_.maps().find(map)) {
                    session->sendPacket(protocol::ClientboundMapItemDataPacket{map, *pixels});
                }
            };
            for (const auto map: changed) {
                if (link.maps.contains(map)) {
                    send(map);
                }
            }
            for (const auto &[map, x, y, pixels]: tiles) {
                constexpr int TILE = game::Maps::TILE;
                if (link.maps.contains(map)) {
                    session->sendPacket(protocol::ClientboundMapItemDataPacket{
                        map, pixels, {.x = x * TILE, .y = y * TILE, .width = TILE, .height = TILE}
                    });
                }
            }
            auto wanted = session->takeMapRequests();
            const auto held = session->player().held().map;
            if (held != 0 && !link.maps.contains(held) && !std::ranges::contains(wanted, held)) {
                wanted.push_back(held); // узяв у руку, а запит не дійшов: показуємо самі
            }
            for (const auto map: wanted) {
                link.maps.insert(map); // навіть якщо картинки ще немає: мод може дати її пізніше
                send(map);
            }
        }
    }

    void Server::announce(const std::string &message) {
        for (const auto &session: players_ | std::views::keys) {
            session->sendPacket(protocol::SystemTextPacket{message});
        }
    }

    void Server::changeTime(const command::Source &source, const game::TimeChange &change) {
        world_.setTime(change.apply(world_.time()));
        sendTime();
        source.reply(std::format("Час: {}", world_.time() % game::DAY_LENGTH));
    }

    void Server::sendTime() {
        const protocol::SetTimePacket packet{world_.time()};
        for (auto *session: players_ | std::views::keys) {
            session->sendPacket(packet);
        }
    }

    void Server::sendNearby(int x, int z, const protocol::OutboundPacket &packet, const Session *except) {
        constexpr int CHUNKS = 4; // далі ефектів однаково не видно
        for (const auto &[session, link]: players_) {
            if (session != except && std::abs((x >> 4) - link.chunkX) <= CHUNKS &&
                std::abs((z >> 4) - link.chunkZ) <= CHUNKS) {
                session->sendPacket(packet);
            }
        }
    }

    void Server::sendEvents(const Session *breaker) {
        for (const auto &event: std::exchange(world_.events(), {})) {
            if (const auto *broken = std::get_if<game::BlockBroken>(&event)) {
                const auto [x, y, z] = broken->at;
                sendNearby(x, z,
                           protocol::LevelEventPacket{
                               protocol::LevelEventPacket::BLOCK_DESTROYED, centerOf(x, y, z),
                               broken->block
                           },
                           broken->collapsed ? nullptr : breaker);
            } else if (const auto *made = std::get_if<game::SoundMade>(&event)) {
                const auto [x, y, z] = made->at;
                sendNearby(x, z, protocol::LevelSoundPacket{soundName(made->sound), centerOf(x, y, z), made->block});
            }
        }
    }

    void Server::sendBlock(Session &session, const BlockPos &at) const {
        session.sendPacket(
            protocol::UpdateBlockPacket{at.x, at.y, at.z, world_.blocks().getBlock(at.x, at.y, at.z)});
        session.sendPacket(
            protocol::UpdateBlockPacket{at.x, at.y, at.z, world_.blocks().getLiquid(at.x, at.y, at.z), 1});
        if (const auto *entity = world_.blocks().entity(at.x, at.y, at.z)) {
            // інакше рамка здавалася б порожньою
            session.sendPacket(protocol::BlockActorDataPacket{
                nameOf(*entity), at.x, at.y, at.z,
                pairFor(*entity, at.x, at.z), framedIn(*entity), textOf(*entity)
            });
        }
    }
} // namespace gc::server
