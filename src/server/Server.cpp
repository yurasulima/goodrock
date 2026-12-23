#include "Server.hpp"
#include "entity/Components.hpp"
#include <spdlog/spdlog.h>

#include <chrono>
#include <tracy/Tracy.hpp>

#include "Replication.hpp"
#include <utility>

namespace gc::server {
    void Server::addSession(std::shared_ptr<Session> session) {
        std::lock_guard lock{mutex_};
        sessions_.push_back(std::move(session));
    }

    void Server::start() {
        thread_ = std::jthread([this](std::stop_token token) { run(token); });
    }

    void Server::stop() {
        thread_.request_stop();
    }

    void Server::run(std::stop_token token) {
        constexpr std::chrono::milliseconds TICK_DURATION{50};
        auto nextTick = std::chrono::steady_clock::now();

        while (!token.stop_requested()) {
            tick();
            nextTick += TICK_DURATION;
            std::this_thread::sleep_until(nextTick);
        }
    }

    void Server::tick() {
        ZoneScoped;




        const auto start = std::chrono::steady_clock::now();
        tickCount_ += 1;
        if (tickCount_ % 20 == 0) {
            // spdlog::info("Tick {}", tickCount_);
        }

        std::lock_guard lock{mutex_};
        const auto removed = std::erase_if(sessions_, [this](const auto &session) {
            if (!session->isClosed()) {
                return false;
            }
            if (const auto it = players_.find(session.get()); it != players_.end()) {
                world_.commands().push(world::Despawn{it->second.entity});
                players_.erase(it);
            }
            return true;
        });
        if (removed > 0) {
            spdlog::info("прибрано сесій: {}, лишилось: {}", removed, sessions_.size());
        }
        for (const auto& session : sessions_) {
            session->tick(chunkCache_);
            if (session->isInGame() && !players_.contains(session.get())) {
                players_.emplace(session.get(), PlayerLink{world_.addPlayer()});
            }
            if (const auto it = players_.find(session.get()); it != players_.end()) {
                if (const auto& p = session->position()) {
                    world_.setPosition(it->second.entity, {p->x, p->y, p->z});
                }
            }
        }
        world_.tick(0.05f);
        // реплікація: світ тільки читається, кожна задача пише у свою сесію
        std::vector<std::pair<Session*, PlayerLink*>> targets;
        targets.reserve(players_.size());
        for (auto& [session, link] : players_) {
            targets.emplace_back(session, &link);
        }

        if (!targets.empty()) {
            tf::Taskflow flow;
            flow.for_each(targets.begin(), targets.end(), [this](const auto& target) {
                replicate(world_.registry(), world_.grid(),
                world_.registry().get<entity::Position>(target.second->entity),
                *target.first, target.second->known);
            });
            executor_.run(flow).wait();
        }
        std::vector<Session *> pending;
        for (const auto &session: sessions_) {
            if (session->hasOutgoing()) {
                pending.push_back(session.get());
            }
        }

        if (!pending.empty()) {
            tf::Taskflow flow;
            flow.for_each(pending.begin(), pending.end(), [](Session *session) { session->flush(); });
            executor_.run(flow).wait();
        }

        tickStats_.add(std::chrono::steady_clock::now() - start);

        FrameMark;
    }
} // namespace gc::server
