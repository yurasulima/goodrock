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
        explicit NamedWorkers(std::string name) : name_{std::move(name)} {}

        // taskflow кличе це в самому потоці, перед першою задачею
        void scheduler_prologue(tf::Worker&) override {
            core::nameThread(name_);
        }
        void scheduler_epilogue(tf::Worker&, std::exception_ptr) override {}

    private:
        std::string name_;
    };
}  // namespace gc::server
