#pragma once

#include <chrono>
#include <cstdint>

namespace gc::core {
    // скільки ресурсів узяв увесь процес сервера
    struct ProcessUsage {
        std::uint64_t memory = 0;  // байтів ОЗП зараз
        std::uint64_t peakMemory = 0;
        double cpuSeconds = 0;  // час роботи всіх потоків разом
    };

    ProcessUsage processUsage();

    // навантаження на процесор між двома викликами update
    class CpuMeter {
    public:
        void update();
        // відсотків від усіх ядер, як у диспетчері завдань
        double load() const {
            return load_;
        }

    private:
        std::chrono::steady_clock::time_point time_ = std::chrono::steady_clock::now();
        double cpuSeconds_ = processUsage().cpuSeconds;
        double load_ = 0;
    };
}  // namespace gc::core
