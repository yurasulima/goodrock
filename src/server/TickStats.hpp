#pragma once

#include <spdlog/spdlog.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <deque>
#include <vector>

namespace gc::server {
    // на що пішов один тік, у мілісекундах
    struct TickTimes {
        std::chrono::steady_clock::time_point start;
        double lock = 0;         // чекали на замок
        double sessions = 0;     // пакети гравців, рух, чанки
        double world = 0;        // моби й предмети
        double replication = 0;  // хто кого бачить
        double network = 0;      // стиснення й надсилання
        double saving = 0;       // раз на 5 секунд: запис і вивантаження

        // частина sessions, у total() вдруге не входить
        double loading = 0;  // нові чанки стають у світ

        double total() const {
            return lock + sessions + world + replication + network + saving;
        }
    };

    class TickStats {
    public:
        struct Summary {
            TickTimes average;
            TickTimes worst;
            double p99 = 0;
            double perSecond = 0;  // TPS, має бути 20
        };

        void add(const TickTimes& times) {
            history_.push_back(times);
            if (history_.size() > WINDOW) {
                history_.pop_front();
            }

            if (count_ == 0 || times.total() > worst_.total()) {
                worst_ = times;
            }
            samples_[count_++] = times.total();
            if (count_ < samples_.size()) {
                return;
            }
            std::ranges::sort(samples_);
            spdlog::info("тік: p50={:.3f} p99={:.3f} max={:.3f} мс", samples_[50], samples_[98], samples_[99]);
            if (worst_.total() > 2) {
                spdlog::info("  найгірший: lock={:.2f} sessions={:.2f} (чанки={:.2f}) world={:.2f} repl={:.2f} flush={:.2f} запис={:.2f}",
                             worst_.lock, worst_.sessions, worst_.loading, worst_.world,
                             worst_.replication, worst_.network, worst_.saving);
            }
            count_ = 0;
        }

        // підсумок за останню хвилину
        Summary summary() const {
            Summary result;
            if (history_.empty()) {
                return result;
            }
            const auto count = static_cast<double>(history_.size());
            std::vector<double> totals;
            for (const auto& times : history_) {
                result.average.lock += times.lock / count;
                result.average.sessions += times.sessions / count;
                result.average.world += times.world / count;
                result.average.replication += times.replication / count;
                result.average.network += times.network / count;
                result.average.saving += times.saving / count;
                totals.push_back(times.total());
            }
            result.worst = *std::ranges::max_element(history_, {}, &TickTimes::total);
            std::ranges::sort(totals);
            result.p99 = totals[(totals.size() - 1) * 99 / 100];

            const std::chrono::duration<double> seconds = history_.back().start - history_.front().start;
            if (seconds.count() > 0) {
                result.perSecond = (count - 1) / seconds.count();
            }
            return result;
        }

    private:
        static constexpr std::size_t WINDOW = 20 * 60;  // хвилина

        std::deque<TickTimes> history_;
        std::array<double, 100> samples_{};
        std::size_t count_ = 0;
        TickTimes worst_;  // найдовший тік з цих ста
    };
}  // namespace gc::server
