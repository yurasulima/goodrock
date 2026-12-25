#pragma once

#include <spdlog/spdlog.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>

namespace gc::server {
    class TickStats {
    public:
        using Duration = std::chrono::steady_clock::duration;

        void add(Duration duration) {
            samples_[count_++] = duration;
            if (count_ < samples_.size()) {
                return;
            }
            std::ranges::sort(samples_);
            const auto ms = [](Duration d) { return std::chrono::duration<double, std::milli>(d).count(); };
            spdlog::info("тік: p50={:.3f} p99={:.3f} max={:.3f} мс", ms(samples_[50]), ms(samples_[98]),
                         ms(samples_[99]));
            count_ = 0;
        }

    private:
        std::array<Duration, 100> samples_{};
        std::size_t count_ = 0;
    };
}  // namespace gc::server
