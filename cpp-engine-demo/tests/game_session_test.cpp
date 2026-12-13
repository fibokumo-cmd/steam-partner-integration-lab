#include "game_session.hpp"
#include "mock_platform_service.hpp"
#include <cassert>
#include <iostream>
int main() {
    platform_demo::MockPlatformService platform;
    const auto early = platform.unlock_achievement("TOO_EARLY");
    assert(!early.success && early.error == platform_demo::PlatformError::NotInitialized);
    assert(platform.state() == platform_demo::PlatformState::Uninitialized);
    assert(platform.initialize().success);
    assert(platform.state() == platform_demo::PlatformState::Ready);
    assert(platform.initialize().success);
    const auto user = platform.current_user();
    assert(user.is_signed_in && user.display_name == "Local Demo Player");
    platform_demo::GameSession session(platform, 3);
    assert(session.score() == 0);
    session.collect_signal(); session.collect_signal();
    assert(!session.achievement_reported());
    session.collect_signal();
    assert(session.achievement_reported());
    assert(platform.unlocked_achievements().size() == 1);
    session.collect_signal();
    assert(platform.unlocked_achievements().size() == 1);
    assert(session.submit_current_score("TEST_BOARD"));
    assert(platform.last_submitted_score() == 4);
    assert(platform.last_leaderboard_id() == "TEST_BOARD");
    const auto invalid = platform.submit_score("", 10);
    assert(!invalid.success && invalid.error == platform_demo::PlatformError::InvalidArgument);
    assert(!platform.submit_score("TEST_BOARD", -1).success);
    platform.run_callbacks(); platform.run_callbacks();
    assert(platform.callbacks_pumped() == 2);
    assert(platform.shutdown().success);
    assert(platform.state() == platform_demo::PlatformState::Uninitialized);
    assert(!platform.submit_score("TEST_BOARD", 1).success);
    platform.run_callbacks();
    assert(platform.callbacks_pumped() == 2);
    std::cout << "All platform adapter lifecycle tests passed.\n";
    return 0;
}
