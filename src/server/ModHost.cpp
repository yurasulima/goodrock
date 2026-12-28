#include "ModHost.hpp"

#include <spdlog/spdlog.h>

#include <exception>
#include <utility>

namespace gc::server {
    ModServer::ModServer(const std::string& name, world::BlockStorage& blocks, Announce announce)
        : log_{spdlog::default_logger()->clone(name)}, blocks_{blocks}, announce_{std::move(announce)} {}

    void ModServer::log(std::string_view text) {
        log_->info("{}", text);
    }

    void ModServer::broadcast(std::string_view text) {
        announce_(std::string{text});
    }

    void ModServer::addCommand(std::string_view name, goodrock::Command command) {
        log_->warn("команда /{} поки не працюватиме: сервер ще не вміє виконувати команди модів", name);
        commands_.insert_or_assign(std::string{name}, std::move(command));
    }

    std::string_view ModServer::blockAt(goodrock::Position where) const {
        const auto& types = blocks_.types();
        const auto* block = types.find(blocks_.getBlock(where.x, where.y, where.z));
        return block ? types.get<world::BlockType>(*block)->name : std::string_view{};
    }

    bool ModServer::setBlock(goodrock::Position where, std::string_view block) {
        const auto* found = blocks_.types().find(block);
        return found && blocks_.setBlock(where.x, where.y, where.z, found->hash);
    }

    ModHost::ModHost(world::BlockStorage& blocks, Announce announce)
        : blocks_{blocks}, announce_{std::move(announce)} {}

    void ModHost::add(mod::LoadedMod loaded) {
        Entry entry{.name = loaded.name,
                    .library = std::move(loaded.library),
                    .server = std::make_unique<ModServer>(loaded.name, blocks_, announce_),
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
}  // namespace gc::server