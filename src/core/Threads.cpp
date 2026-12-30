#include "Threads.hpp"

#include <algorithm>
#include <functional>
#include <utility>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
// tlhelp32.h потребує windows.h перед собою
#include <tlhelp32.h>
#else
#include <pthread.h>
#include <unistd.h>

#include <filesystem>
#include <fstream>
#include <sstream>
#include <system_error>
#endif

namespace gc::core {
#ifdef _WIN32
    namespace {
        std::string nameOf(HANDLE thread) {
            PWSTR wide = nullptr;
            if (FAILED(GetThreadDescription(thread, &wide))) {
                return {};
            }
            std::string name;
            const int size = WideCharToMultiByte(CP_UTF8, 0, wide, -1, nullptr, 0, nullptr, nullptr);
            if (size > 1) {
                name.resize(static_cast<std::size_t>(size));
                WideCharToMultiByte(CP_UTF8, 0, wide, -1, name.data(), size, nullptr, nullptr);
                name.pop_back();  // нуль у кінці
            }
            LocalFree(wide);
            return name;
        }

        double cpuSecondsOf(HANDLE thread) {
            FILETIME created, exited, kernel, user;
            if (!GetThreadTimes(thread, &created, &exited, &kernel, &user)) {
                return 0;
            }
            const auto seconds = [](const FILETIME& t) {  // одиниця: 100 наносекунд
                return static_cast<double>((std::uint64_t{t.dwHighDateTime} << 32) | t.dwLowDateTime) / 1e7;
            };
            return seconds(kernel) + seconds(user);
        }
    }  // namespace

    void nameThread(std::string_view name) {
        SetThreadDescription(GetCurrentThread(), std::wstring{name.begin(), name.end()}.c_str());
    }

    void raisePriority() {
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
    }

    std::vector<ThreadUsage> threadUsage() {
        std::vector<ThreadUsage> threads;
        // Windows віддає потоки всього комп'ютера, свої вибираємо самі
        const HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
        if (snapshot == INVALID_HANDLE_VALUE) {
            return threads;
        }
        THREADENTRY32 entry{};
        entry.dwSize = sizeof(entry);
        for (BOOL more = Thread32First(snapshot, &entry); more; more = Thread32Next(snapshot, &entry)) {
            if (entry.th32OwnerProcessID != GetCurrentProcessId()) {
                continue;
            }
            const HANDLE thread = OpenThread(THREAD_QUERY_LIMITED_INFORMATION, FALSE, entry.th32ThreadID);
            if (!thread) {
                continue;  // встиг завершитися
            }
            threads.push_back({.id = entry.th32ThreadID, .name = nameOf(thread), .cpuSeconds = cpuSecondsOf(thread)});
            CloseHandle(thread);
        }
        CloseHandle(snapshot);
        return threads;
    }
#else
    void nameThread(std::string_view name) {
        pthread_setname_np(pthread_self(), std::string{name.substr(0, 15)}.c_str());
    }

    void raisePriority() {}

    std::vector<ThreadUsage> threadUsage() {
        std::vector<ThreadUsage> threads;
        const auto ticksPerSecond = static_cast<double>(sysconf(_SC_CLK_TCK));
        std::error_code error;
        for (const auto& entry : std::filesystem::directory_iterator{"/proc/self/task", error}) {
            std::string line;
            if (!std::getline(std::ifstream{entry.path() / "stat"}, line)) {
                continue;  // встиг завершитися
            }
            // "123 (назва) S ...": у назві можуть бути пробіли й дужки
            const auto open = line.find('(');
            const auto close = line.rfind(')');
            std::istringstream rest{line.substr(close + 1)};
            std::string skipped;
            for (int i = 0; i < 11; ++i) {  // від стану до cmajflt
                rest >> skipped;
            }
            double user = 0;
            double kernel = 0;
            rest >> user >> kernel;
            threads.push_back({.id = std::stoull(entry.path().filename().string()),
                               .name = line.substr(open + 1, close - open - 1),
                               .cpuSeconds = (user + kernel) / ticksPerSecond});
        }
        return threads;
    }
#endif

    void ThreadMeter::update() {
        const auto threads = threadUsage();
        const auto now = std::chrono::steady_clock::now();

        std::lock_guard lock{mutex_};
        const double passed = std::chrono::duration<double>(now - time_).count();
        if (passed <= 0) {
            return;
        }
        std::map<std::string, ThreadGroup> byName;
        std::map<std::uint64_t, double> cpuSeconds;
        for (const auto& thread : threads) {
            // нового потоку минулого разу ще не було, тож увесь його час припав на цей проміжок
            const auto it = cpuSeconds_.find(thread.id);
            const double before = it == cpuSeconds_.end() ? 0 : it->second;
            auto& group = byName[thread.name];
            group.name = thread.name;
            ++group.count;
            // менше нуля буває, коли номер завершеного потоку дістався новому
            group.load += std::max(0., thread.cpuSeconds - before) / passed * 100;
            cpuSeconds.emplace(thread.id, thread.cpuSeconds);
        }
        groups_.clear();
        for (auto& [name, group] : byName) {
            groups_.push_back(std::move(group));
        }
        std::ranges::stable_sort(groups_, std::greater{}, &ThreadGroup::load);
        cpuSeconds_ = std::move(cpuSeconds);
        time_ = now;
    }

    std::vector<ThreadGroup> ThreadMeter::groups() const {
        std::lock_guard lock{mutex_};
        return groups_;
    }

    std::map<std::uint64_t, double> ThreadMeter::cpuById() {
        std::map<std::uint64_t, double> result;
        for (const auto& thread : threadUsage()) {
            result.emplace(thread.id, thread.cpuSeconds);
        }
        return result;
    }
}  // namespace gc::core
