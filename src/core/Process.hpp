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

    // Ловить Ctrl+C і закриття вікна: процес не вмирає одразу, а встигає зберегтися.
    // Викликати один раз, на початку main
    void catchShutdown();
    void requestShutdown();    // зупинитися з власної волі, ніби натиснули Ctrl+C
    bool shutdownRequested();  // true, коли сервер попросили зупинитися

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
