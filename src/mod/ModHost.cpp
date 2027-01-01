#include "ModHost.hpp"

#include <spdlog/spdlog.h>

#include <cmath>
#include <exception>
#include <filesystem>
#include <utility>

#include "Picture.hpp"
#include "game/mobs/Mobs.hpp"
#include "protocol/packets/MovePlayerPacket.hpp"
#include "protocol/packets/TextPacket.hpp"
#include "world/item/Items.hpp"

namespace gc::mod {
    goodrock::Position ModPlayer::position() const {
        const auto& feet = session_.position() ? *session_.position() : session_.spawn();
        return {static_cast<int>(std::floor(feet.x)), static_cast<int>(std::floor(feet.y)),
                static_cast<int>(std::floor(feet.z))};
    }

    goodrock::Vec3 ModPlayer::exactPosition() const {
        const auto& feet = session_.position() ? *session_.position() : session_.spawn();
        return {feet.x, feet.y, feet.z};
    }

    void ModPlayer::setPosition(goodrock::Vec3 pos) {
        const auto& current = session_.position() ? *session_.position() : session_.spawn();
        const float dx = pos.x - current.x;
        const float dy = pos.y - current.y;
        const float dz = pos.z - current.z;
        const float distSq = dx * dx + dy * dy + dz * dz;

        const protocol::Vec3 feet{pos.x, pos.y, pos.z};
        session_.setPosition(feet);

        // Надсилаємо пакет лише коли позиція реально змінилася, щоб уникнути сіпання клієнта (rubberbanding)
        if (distSq > 0.0025f) {
            const auto& look = session_.player().look();
            session_.sendPacket(protocol::MovePlayerPacket{feet, look.pitch, look.yaw, look.headYaw});
        }
    }

    float ModPlayer::pitch() const {
        return session_.player().look().pitch;
    }

    float ModPlayer::yaw() const {
        return session_.player().look().yaw;
    }

    float ModPlayer::headYaw() const {
        return session_.player().look().headYaw;
    }

    bool ModPlayer::isSneaking() const {
        return session_.player().isSneaking();
    }

    bool ModPlayer::isSprinting() const {
        return session_.player().isSprinting();
    }

    void ModPlayer::resetFall() {
        session_.player().fall() = {};
    }

    void ModPlayer::send(std::string_view text) {
        session_.sendPacket(protocol::SystemTextPacket{std::string{text}});
    }

    bool ModPlayer::give(std::string_view item, int count) {
        const auto* found = world::items().find(item);
        if (!found || count <= 0) {
            return false;
        }
        const int left = session_.player().inventory().add(found->id, count);
        session_.sendInventory();
        return left == 0;
    }

    bool ModPlayer::giveMap(std::string_view picture) {
        const auto map = game::Maps::idOf(picture);
        if (!maps_.find(map)) {
            return false;
        }
        const int left = session_.player().inventory().add(world::itemId("minecraft:filled_map"), 1, 0, map);
        session_.sendInventory();
        return left == 0;
    }

    ModServer::ModServer(const std::string& name, game::World& world, Announce announce)
        : log_{spdlog::default_logger()->clone(name)}, world_{world}, announce_{std::move(announce)} {}

    void ModServer::log(std::string_view text) {
        log_->info("{}", text);
    }

    void ModServer::broadcast(std::string_view text) {
        announce_(std::string{text});
    }

    void ModServer::addCommand(std::string_view name, goodrock::Command command) {
        commands_.insert_or_assign(std::string{name}, std::move(command));
    }

    std::string_view ModServer::blockAt(goodrock::Position where) const {
        const auto& types = world_.blocks().types();
        const auto* block = types.find(world_.blocks().getBlock(where.x, where.y, where.z));
        return block ? types.get<world::BlockType>(*block)->name : std::string_view{};
    }

    std::string ModServer::blockProperty(goodrock::Position where, std::string_view property) const {
        const auto& blocks = world_.blocks();
        const auto hash = blocks.getBlock(where.x, where.y, where.z);
        const auto* block = blocks.types().find(hash);
        return block ? blocks.types().propertyValue(*block, property) : "";
    }

    bool ModServer::setBlock(goodrock::Position where, std::string_view block) {
        const auto* found = world_.blocks().types().find(block);
        return found && world_.blocks().setBlock(where.x, where.y, where.z, found->hash);
    }

    bool ModServer::spawnMob(std::string_view mob, goodrock::Position where, bool walks) {
        const auto type = game::mobs().find(mob);
        if (type.empty()) {
            return false;
        }
        world_.commands().push(game::SpawnMob{.position = {.x = static_cast<float>(where.x) + 0.5f,
                                                           .y = static_cast<float>(where.y),
                                                           .z = static_cast<float>(where.z) + 0.5f},
                                              .type = type,
                                              .walks = walks});
        return true;
    }

    bool ModServer::setMap(std::string_view picture, std::span<const goodrock::Color> pixels) {
        if (pixels.size() * 4 != game::Maps::BYTES) {
            log_->error("картинка {}: точок {}, а треба {}", picture, pixels.size(), game::Maps::BYTES / 4);
            return false;
        }
        game::Maps::Pixels bytes;
        bytes.reserve(game::Maps::BYTES);
        for (const auto& [red, green, blue, alpha] : pixels) {
            bytes.insert(bytes.end(), {red, green, blue, alpha});
        }
        world_.maps().set(game::Maps::idOf(picture), std::move(bytes));
        return true;
    }

    bool ModServer::loadMap(std::string_view picture, std::string_view file) {
        try {
            const std::filesystem::path path{std::u8string{file.begin(), file.end()}};  // назва файлу в UTF-8
            world_.maps().set(game::Maps::idOf(picture), loadPicture(path));
            return true;
        } catch (const std::exception& e) {
            log_->error("картинка {} із файлу {}: {}", picture, file, e.what());
            return false;
        }
    }

    std::vector<std::reference_wrapper<goodrock::Player>> ModServer::players() {
        std::vector<std::reference_wrapper<goodrock::Player>> result;
        result.reserve(activePlayers_.size());
        for (auto& p : activePlayers_) {
            result.push_back(*p);
        }
        return result;
    }

    void ModServer::setActivePlayers(std::vector<std::shared_ptr<ModPlayer>> players) {
        activePlayers_ = std::move(players);
    }

    const goodrock::Command* ModServer::findCommand(const std::string& name) const {
        const auto it = commands_.find(name);
        return it == commands_.end() ? nullptr : &it->second;
    }

    ModHost::ModHost(game::World& world, Announce announce) : world_{world}, announce_{std::move(announce)} {}

    void ModHost::add(LoadedMod loaded) {
        Entry entry{.name = loaded.name,
                    .library = std::move(loaded.library),
                    .server = std::make_unique<ModServer>(loaded.name, world_, announce_),
                    .mod = std::move(loaded.mod)};
        try {
            entry.mod->onEnable(*entry.server);
        } catch (const std::exception& e) {
            spdlog::error("мод {} не ввімкнувся: {}", entry.name, e.what());
            return;
        }
        spdlog::info("Мод увімкнено: {}", entry.name);
        mods_.push_back(std::move(entry));
    }

    bool ModHost::runCommand(goodrock::Player& player, std::string_view line) {
        const auto space = line.find(' ');
        const std::string name{line.substr(0, space)};
        const auto arguments = space == std::string_view::npos ? std::string_view{} : line.substr(space + 1);
        for (const auto& entry : mods_) {
            const auto* command = entry.server->findCommand(name);
            if (!command) {
                continue;
            }
            try {
                (*command)(player, arguments);
            } catch (const std::exception& e) {
                spdlog::error("[{}] помилка в команді /{}: {}", entry.name, name, e.what());
            }
            return true;
        }
        return false;
    }

    void ModHost::onTick(const std::vector<std::shared_ptr<server::Session>>& sessions) {
        for (const auto& entry : mods_) {
            std::vector<std::shared_ptr<ModPlayer>> active;
            for (const auto& s : sessions) {
                if (s && s->isInGame()) {
                    active.push_back(std::make_shared<ModPlayer>(*s, world_.maps(), std::hash<std::string_view>{}(s->identity().name)));
                }
            }
            entry.server->setActivePlayers(std::move(active));
            try {
                entry.mod->onTick();
            } catch (const std::exception& e) {
                spdlog::error("[{}] помилка в onTick: {}", entry.name, e.what());
            }
        }
    }

    void ModHost::onJoin(server::Session& session) {
        ModPlayer player{session, world_.maps(), std::hash<std::string_view>{}(session.identity().name)};
        for (const auto& entry : mods_) {
            try {
                entry.mod->onJoin(player);
            } catch (const std::exception& e) {
                spdlog::error("[{}] помилка в onJoin: {}", entry.name, e.what());
            }
        }
    }

    void ModHost::onLeave(server::Session& session) {
        ModPlayer player{session, world_.maps(), std::hash<std::string_view>{}(session.identity().name)};
        for (const auto& entry : mods_) {
            try {
                entry.mod->onLeave(player);
            } catch (const std::exception& e) {
                spdlog::error("[{}] помилка в onLeave: {}", entry.name, e.what());
            }
        }
    }

    bool ModHost::onChat(server::Session& session, std::string_view message) {
        ModPlayer player{session, world_.maps(), std::hash<std::string_view>{}(session.identity().name)};
        for (const auto& entry : mods_) {
            try {
                if (!entry.mod->onChat(player, message)) {
                    return false;
                }
            } catch (const std::exception& e) {
                spdlog::error("[{}] помилка в onChat: {}", entry.name, e.what());
            }
        }
        return true;
    }

    bool ModHost::onBreak(server::Session& session, goodrock::Position pos, std::string_view block) {
        ModPlayer player{session, world_.maps(), std::hash<std::string_view>{}(session.identity().name)};
        for (const auto& entry : mods_) {
            try {
                if (!entry.mod->onBreak(player, pos, block)) {
                    return false;
                }
            } catch (const std::exception& e) {
                spdlog::error("[{}] помилка в onBreak: {}", entry.name, e.what());
            }
        }
        return true;
    }

    bool ModHost::onPlace(server::Session& session, goodrock::Position pos, std::string_view block) {
        ModPlayer player{session, world_.maps(), std::hash<std::string_view>{}(session.identity().name)};
        for (const auto& entry : mods_) {
            try {
                if (!entry.mod->onPlace(player, pos, block)) {
                    return false;
                }
            } catch (const std::exception& e) {
                spdlog::error("[{}] помилка в onPlace: {}", entry.name, e.what());
            }
        }
        return true;
    }
}  // namespace gc::mod
