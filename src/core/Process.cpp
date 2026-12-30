#include "Process.hpp"

#include <algorithm>
#include <atomic>
#include <thread>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
// psapi.h потребує windows.h перед собою
#include <psapi.h>
#else
#include <sys/resource.h>
#include <unistd.h>

#include <csignal>
#include <fstream>
#endif

namespace gc::core {
    namespace {
        std::atomic<bool> stopping = false;

#ifdef _WIN32
        // Windows викликає це в окремому потоці
        BOOL WINAPI onConsoleEvent(DWORD event) {
            stopping = true;
            if (event != CTRL_C_EVENT && event != CTRL_BREAK_EVENT) {
                // Вікно закривають: щойно ми повернемося, Windows уб'є процес.
                // Тож спимо, поки main збереже світ і завершиться сам. На це є близько 5 секунд
                Sleep(INFINITE);
            }
            return TRUE;
        }
#endif
    }  // namespace

    void requestShutdown() {
        stopping = true;
    }

    bool shutdownRequested() {
        return stopping;
    }

#ifdef _WIN32
    void catchShutdown() {
        SetConsoleCtrlHandler(onConsoleEvent, TRUE);
    }

    ProcessUsage processUsage() {
        ProcessUsage usage;
        PROCESS_MEMORY_COUNTERS_EX memory{};
        if (K32GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&memory),
                                    sizeof(memory))) {
            usage.memory = memory.WorkingSetSize;
            usage.peakMemory = memory.PeakWorkingSetSize;
            usage.privateMemory = memory.PrivateUsage;
        }
        FILETIME created, exited, kernel, user;
        if (GetProcessTimes(GetCurrentProcess(), &created, &exited, &kernel, &user)) {
            const auto seconds = [](const FILETIME& t) {  // одиниця: 100 наносекунд
                return static_cast<double>((std::uint64_t{t.dwHighDateTime} << 32) | t.dwLowDateTime) / 1e7;
            };
            usage.cpuSeconds = seconds(kernel) + seconds(user);
        }
        return usage;
    }

    SystemMemory systemMemory() {
        MEMORYSTATUSEX status{};
        status.dwLength = sizeof(status);
        if (!GlobalMemoryStatusEx(&status)) {
            return {};
        }
        return {.total = status.ullTotalPhys, .available = status.ullAvailPhys};
    }
#else
    ProcessUsage processUsage() {
        ProcessUsage usage;
        std::uint64_t total = 0;
        std::uint64_t resident = 0;
        std::uint64_t shared = 0;
        if (std::ifstream{"/proc/self/statm"} >> total >> resident >> shared) {
            const auto page = static_cast<std::uint64_t>(sysconf(_SC_PAGESIZE));
            usage.memory = resident * page;
            usage.privateMemory = (resident - shared) * page;
        }
        rusage times{};
        if (getrusage(RUSAGE_SELF, &times) == 0) {
            const auto seconds = [](const timeval& t) {
                return static_cast<double>(t.tv_sec) + static_cast<double>(t.tv_usec) / 1e6;
            };
            usage.peakMemory = static_cast<std::uint64_t>(times.ru_maxrss) * 1024;
            usage.cpuSeconds = seconds(times.ru_utime) + seconds(times.ru_stime);
        }
        return usage;
    }

    SystemMemory systemMemory() {
        const auto page = static_cast<std::uint64_t>(sysconf(_SC_PAGESIZE));
        return {.total = static_cast<std::uint64_t>(sysconf(_SC_PHYS_PAGES)) * page,
                .available = static_cast<std::uint64_t>(sysconf(_SC_AVPHYS_PAGES)) * page};
    }

    void catchShutdown() {
        std::signal(SIGINT, [](int) { stopping = true; });
        std::signal(SIGTERM, [](int) { stopping = true; });
    }
#endif

    void CpuMeter::update() {
        const auto now = std::chrono::steady_clock::now();
        const double cpuSeconds = processUsage().cpuSeconds;
        const double passed = std::chrono::duration<double>(now - time_).count();
        if (passed > 0) {
            const auto cores = std::max(1u, std::thread::hardware_concurrency());
            load_ = (cpuSeconds - cpuSeconds_) / passed / cores * 100;
        }
        time_ = now;
        cpuSeconds_ = cpuSeconds;
    }
}  // namespace gc::core
