#include "game_session.hpp"
#include "mock_platform_service.hpp"

#include <cassert>
#include <iostream>

int main() {
    platform_demo::MockPlatformService platform;
    platform_demo::GameSession session(platform, 3);

    assert(session.score() == 0);
    session.collect_signal();
    session.collect_signal();
    assert(!session.achievement_reported());
    session.collect_signal();
    assert(session.achievement_reported());
    assert(platform.unlocked_achievements().size() == 1);
    session.collect_signal();
    assert(platform.unlocked_achievements().size() == 1);

    assert(session.submit_current_score("TEST_BOARD"));
    assert(platform.last_submitted_score() == 4);
    assert(platform.last_leaderboard_id() == "TEST_BOARD");
    assert(!platform.submit_score("", 10));
    assert(!platform.submit_score("TEST_BOARD", -1));

    std::cout << "All platform adapter tests passed.\n";
    return 0;
}
