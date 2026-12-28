#pragma once

#include <spdlog/logger.h>

#include <cstdint>
#include <functional>
#include <goodrock/Mod.hpp>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "mod/LoadedMod.hpp"
#include "world/BlockStorage.hpp"

namespace gc::server {
    using Announce = std::function<void(const std::string&)>;

    // сервер очима одного мода
    class ModServer final : public goodrock::Server {
    public:
        ModServer(const std::string& name, world::BlockStorage& blocks, Announce announce);

        void log(std::string_view text) override;
        void broadcast(std::string_view text) override;
        void addCommand(std::string_view name, goodrock::Command command) override;
        std::string_view blockAt(goodrock::Position where) const override;
        bool setBlock(goodrock::Position where, std::string_view block) override;

    private:
        std::shared_ptr<spdlog::logger> log_;  // пише [назву мода] замість [Server]
        world::BlockStorage& blocks_;
        Announce announce_;
        std::unordered_map<std::string, goodrock::Command> commands_;
    };

    // усі ввімкнені моди
    class ModHost {
    public:
        ModHost(world::BlockStorage& blocks, Announce announce);

        // вмикає мод; якщо він кидає виняток, сервер працює без нього
        void add(mod::LoadedMod loaded);

    private:
        // Порядок полів важливий: знищуються знизу вгору, і код мода має зникнути останнім
        struct Entry {
            std::string name;
            std::shared_ptr<void> library;
            std::unique_ptr<ModServer> server;  // тут команди, їхній код теж у бібліотеці
            std::unique_ptr<goodrock::Mod, void (*)(goodrock::Mod*)> mod;
        };

        world::BlockStorage& blocks_;
        Announce announce_;
        std::vector<Entry> mods_;
    };
}  // namespace gc::server