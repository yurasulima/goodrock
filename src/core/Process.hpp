#pragma once

#include <chrono>
#include <cstdint>

namespace gc::core {
    struct ProcessUsage {
        std::uint64_t memory = 0;  // байтів ОЗП зараз
        std::uint64_t peakMemory = 0;
        std::uint64_t privateMemory = 0;  // виділено лише для нас, навіть якщо воно зараз у файлі підкачки
        double cpuSeconds = 0;  // час роботи всіх потоків разом
    };

    ProcessUsage processUsage();

    // пам'ять усього комп'ютера, у байтах
    struct SystemMemory {
        std::uint64_t total = 0;
        std::uint64_t available = 0;
    };

    SystemMemory systemMemory();

    // Ловить Ctrl+C і закриття вікна: процес не вмирає одразу, а встигає зберегтися.
    // Викликати один раз, на початку main
    void catchShutdown();
    void requestShutdown();  // зупинитися з власної волі, ніби натиснули Ctrl+C
    bool shutdownRequested();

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
