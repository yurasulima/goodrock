#include "ModHost.hpp"

#include <spdlog/spdlog.h>

#include <cmath>
#include <exception>
#include <filesystem>
#include <utility>

#include "Picture.hpp"
#include "game/mobs/Mobs.hpp"
#include "protocol/packets/TextPacket.hpp"
#include "world/item/Items.hpp"

namespace gc::mod {
    goodrock::Position ModPlayer::position() const {
        const auto& feet = session_.position() ? *session_.position() : session_.spawn();
        return {static_cast<int>(std::floor(feet.x)), static_cast<int>(std::floor(feet.y)),
                static_cast<int>(std::floor(feet.z))};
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
}  // namespace gc::mod
