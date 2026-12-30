#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <map>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

namespace gc::core {
    // Назва поточного потоку для /os, зневаджувача й диспетчера.
    // Латиницею і до 15 символів: довших Linux не приймає
    void nameThread(std::string_view name);
    // Поточний потік важливіший за звичайні програми: Windows рідше забирає в нього процесор.
    // На Linux нічого не робить, бо там для цього потрібні права адміністратора
    void raisePriority();

    struct ThreadUsage {
        std::uint64_t id = 0;
        std::string name;  // порожня, якщо потік ніхто не назвав
        double cpuSeconds = 0;
    };

    // усі потоки процесу, і ті, що створили бібліотеки
    std::vector<ThreadUsage> threadUsage();

    // однойменні потоки разом
    struct ThreadGroup {
        std::string name;
        std::size_t count = 0;
        double load = 0;  // відсотків одного ядра: два повністю зайняті потоки дають 200
    };

    // навантаження потоків між двома останніми викликами update; усе можна кликати з різних потоків
    class ThreadMeter {
    public:
        void update();
        // найзайнятіші спершу; порожньо, поки update ще не кликали
        std::vector<ThreadGroup> groups() const;

    private:
        static std::map<std::uint64_t, double> cpuById();

        mutable std::mutex mutex_;
        std::chrono::steady_clock::time_point time_ = std::chrono::steady_clock::now();
        std::map<std::uint64_t, double> cpuSeconds_ = cpuById();  // за номером потоку
        std::vector<ThreadGroup> groups_;
    };
}  // namespace gc::core
