#include "Server.hpp"

#include <algorithm>
#include <cmath>
#include <ranges>
#include <string_view>

#include "entity/Components.hpp"
#include "game/Beds.hpp"
#include "protocol/packets/SleepPackets.hpp"
#include "protocol/packets/TextPacket.hpp"

// Сон і відродження біля ліжка
namespace gc::server {
    void Server::goToBed(Session& session, const BlockPos& at) {
        auto& link = players_.at(&session);
        const auto head = game::bedHead(world_.blocks(), at);
        if (!head || link.bed) {
            return;
        }
        const auto tell = [&session](std::string_view text) { session.sendPacket(protocol::SystemTextPacket{text}); };

        const auto& feet = world_.registry().get<entity::Position>(link.entity);
        const float dx = feet.x - (static_cast<float>(head->x) + 0.5f);
        const float dy = feet.y - static_cast<float>(head->y);
        const float dz = feet.z - (static_cast<float>(head->z) + 0.5f);
        if (std::hypot(dx, dy, dz) > 4.f) {
            tell("Ліжко задалеко");
            return;
        }
        if (session.player().spawnpoint() != head) {
            session.player().setSpawnpoint(head);
            tell("Точку відродження встановлено");
        }
        if (!game::isBedtime(world_.time())) {
            tell("Спати можна лише вночі");
            return;
        }
        if (std::ranges::any_of(players_, [&](const auto& player) { return player.second.bed == head; })) {
            tell("Це ліжко зайняте");
            return;
        }
        if (!session.player().isCreative() && game::isMonsterNear(world_, *head)) {
            tell("Зараз не заснути: поруч монстри");
            return;
        }
        link.bed = head;
        link.asleepAt = tickCount_;
        showSleep(session, link);
    }

    void Server::updateSleep(Session& session, PlayerLink& link) {
        const bool wantsUp = session.takeWakeRequest();
        if (!link.bed) {
            return;
        }
        const bool isHurt = link.hurtAt >= link.asleepAt || session.player().isDead();
        const bool isBroken = game::bedHead(world_.blocks(), *link.bed) != link.bed;
        if (wantsUp || isHurt || isBroken || !game::isBedtime(world_.time())) {
            link.bed.reset();
            showSleep(session, link);
        }
    }

    void Server::skipNight() {
        constexpr std::uint64_t FALLING_ASLEEP = 100;  // п'ять секунд, поки в клієнта темніє екран
        const bool allAsleep = std::ranges::all_of(players_, [&](const auto& player) {
            return player.second.bed && tickCount_ >= player.second.asleepAt + FALLING_ASLEEP;
        });
        if (players_.empty() || !allAsleep) {
            return;
        }
        const auto now = world_.time();
        world_.setTime(now - now % game::DAY_LENGTH + game::DAY_LENGTH);  // наступний схід сонця
        sendTime();
        // розбудить усіх updateSleep: наступного тіка вже день
    }

    void Server::showSleep(Session& session, const PlayerLink& link) {
        const auto show = [&link](Session& viewer, std::uint64_t id) {
            viewer.sendPacket(protocol::SleepPacket{id, link.bed});
            if (!link.bed) {
                viewer.sendPacket(protocol::WakeUpPacket{id});
            }
        };
        show(session, 1);  // сам для себе гравець завжди має номер 1
        const auto id = world_.registry().get<entity::NetworkActor>(link.entity).runtimeId;
        for (const auto& [other, otherLink] : players_) {
            if (otherLink.knownPlayers.contains(id)) {
                show(*other, id);
            }
        }
    }

    std::optional<core::Vec3> Server::respawnPoint(Session& session, const PlayerLink& link) {
        constexpr std::uint64_t PATIENCE = 100;  // довше чанк не чекаємо
        const auto home = session.player().spawnpoint();
        if (!home) {
            return spawn_;
        }
        const int cx = home->x >> 4;
        const int cz = home->z >> 4;
        const bool isLoaded = world_.blocks().chunk(cx, cz) != nullptr;
        if (!isLoaded && tickCount_ < link.respawnAsked + PATIENCE) {
            loader_.request(background_, world_.blocks(), cx, cz);
            return std::nullopt;
        }
        if (const auto spot = game::spotNearBed(world_.blocks(), *home)) {
            return core::Vec3{static_cast<float>(spot->x) + 0.5f, static_cast<float>(spot->y),
                              static_cast<float>(spot->z) + 0.5f};
        }
        if (isLoaded) {
            session.player().setSpawnpoint(std::nullopt);
            session.sendPacket(protocol::SystemTextPacket{"Вашого ліжка немає або підхід до нього перекрито"});
        }
        return spawn_;
    }
}  // namespace gc::server