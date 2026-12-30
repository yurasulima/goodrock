#pragma once

#include <exception>
#include <memory>
#include <string>
#include <taskflow/taskflow.hpp>
#include <utility>

#include "core/Threads.hpp"

namespace gc::server {
    // дає потокам tf::Executor назву, щоб їх було видно в /os threads
    class NamedWorkers final : public tf::WorkerInterface {
    public:
        explicit NamedWorkers(std::string name, bool urgent = false) : name_{std::move(name)}, urgent_{urgent} {}

        // taskflow кличе це в самому потоці, перед першою задачею
        void scheduler_prologue(tf::Worker&) override {
            core::nameThread(name_);
            if (urgent_) {
                core::raisePriority();
            }
        }
        void scheduler_epilogue(tf::Worker&, std::exception_ptr) override {}

    private:
        std::string name_;
        bool urgent_;  // тік чекає на ці потоки
    };
}  // namespace gc::server
