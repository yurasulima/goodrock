#include <spdlog/spdlog.h>

#include <catch2/catch_test_case_info.hpp>
#include <catch2/reporters/catch_reporter_event_listener.hpp>
#include <catch2/reporters/catch_reporter_registrars.hpp>

namespace {
    // без сотень рядків «гравець заспавнився!»: у виводі тестів має бути видно лише помилки
    class QuietLogs final : public Catch::EventListenerBase {
    public:
        using Catch::EventListenerBase::EventListenerBase;

        void testRunStarting(const Catch::TestRunInfo&) override {
            spdlog::set_level(spdlog::level::off);
        }
    };
}  // namespace

CATCH_REGISTER_LISTENER(QuietLogs)
