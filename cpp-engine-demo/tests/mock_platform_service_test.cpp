#include "mock_platform_service.hpp"

#include <cassert>
#include <iostream>

using platform_demo::MockPlatformService;
using platform_demo::PlatformError;
using platform_demo::PlatformState;

int main() {
    MockPlatformService service;

    assert(service.state() == PlatformState::Uninitialized);
    assert(!service.current_user().is_signed_in);
    assert(!service.unlock_achievement("SIGNAL_COLLECTOR").success);
    assert(service.unlock_achievement("SIGNAL_COLLECTOR").error == PlatformError::NotInitialized);
    assert(!service.submit_score("signal_sprint", 10).success);

    const auto initialized = service.initialize();
    assert(initialized.success);
    assert(service.state() == PlatformState::Ready);
    assert(service.current_user().is_signed_in);
    assert(service.current_user().display_name == "Local Demo Player");

    assert(!service.unlock_achievement("").success);
    assert(service.unlock_achievement("").error == PlatformError::InvalidArgument);
    assert(!service.submit_score("", 10).success);
    assert(!service.submit_score("signal_sprint", -1).success);

    assert(service.unlock_achievement("SIGNAL_COLLECTOR").success);
    assert(service.unlocked_achievements().size() == 1);
    // Repeating the same achievement is idempotent in the mock backend.
    assert(service.unlock_achievement("SIGNAL_COLLECTOR").success);
    assert(service.unlocked_achievements().size() == 1);

    assert(service.submit_score("signal_sprint", 42).success);
    assert(service.last_leaderboard_id() == "signal_sprint");
    assert(service.last_submitted_score() == 42);

    service.run_callbacks();
    service.run_callbacks();
    assert(service.callbacks_pumped() == 2);

    assert(service.shutdown().success);
    assert(service.state() == PlatformState::Uninitialized);
    assert(!service.current_user().is_signed_in);
    assert(!service.submit_score("signal_sprint", 10).success);
    assert(service.shutdown().success); // shutdown is idempotent

    std::cout << "Mock platform service tests passed.\n";
    return 0;
}
