#pragma once

#include <spdlog/logger.h>

#include <cstdint>
#include <functional>
#include <goodrock/Mod.hpp>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "LoadedMod.hpp"
#include "game/World.hpp"
#include "server/Session.hpp"

namespace gc::mod {
    using Announce = std::function<void(const std::string&)>;

    // гравець очима модів
    class ModPlayer final : public goodrock::Player {
    public:
        ModPlayer(server::Session& session, game::Maps& maps, std::uint64_t id)
            : session_{session}, maps_{maps}, id_{id} {}

        std::uint64_t id() const override {
            return id_;
        }
        std::string_view name() const override {
            return session_.identity().name;
        }
        bool isCreative() const override {
            return session_.player().isCreative();
        }
        goodrock::Position position() const override;
        void send(std::string_view text) override;
        bool give(std::string_view item, int count) override;
        bool giveMap(std::string_view picture) override;

    private:
        server::Session& session_;
        game::Maps& maps_;
        std::uint64_t id_;
    };

    // сервер очима одного мода
    class ModServer final : public goodrock::Server {
    public:
        ModServer(const std::string& name, game::World& world, Announce announce);

        void log(std::string_view text) override;
        void broadcast(std::string_view text) override;
        void addCommand(std::string_view name, goodrock::Command command) override;
        std::string_view blockAt(goodrock::Position where) const override;
        bool setBlock(goodrock::Position where, std::string_view block) override;
        bool spawnMob(std::string_view mob, goodrock::Position where, bool walks) override;
        bool setMap(std::string_view picture, std::span<const goodrock::Color> pixels) override;
        bool loadMap(std::string_view picture, std::string_view file) override;

        // nullptr, якщо цей мод такої команди не додавав
        const goodrock::Command* findCommand(const std::string& name) const;

    private:
        std::shared_ptr<spdlog::logger> log_;  // пише [назву мода] замість [Server]
        game::World& world_;
        Announce announce_;
        std::unordered_map<std::string, goodrock::Command> commands_;
    };

    // усі ввімкнені моди
    class ModHost {
    public:
        ModHost(game::World& world, Announce announce);

        // вмикає мод; якщо він кидає виняток, сервер працює без нього
        void add(LoadedMod loaded);
        // line без "/"; false, якщо такої команди немає в жодного мода
        bool runCommand(goodrock::Player& player, std::string_view line);

    private:
        // Порядок полів важливий: знищуються знизу вгору, і код мода має зникнути останнім
        struct Entry {
            std::string name;
            std::shared_ptr<void> library;
            std::unique_ptr<ModServer> server;  // тут команди, їхній код теж у бібліотеці
            std::unique_ptr<goodrock::Mod, void (*)(goodrock::Mod*)> mod;
        };

        game::World& world_;
        Announce announce_;
        std::vector<Entry> mods_;
    };
}  // namespace gc::mod
