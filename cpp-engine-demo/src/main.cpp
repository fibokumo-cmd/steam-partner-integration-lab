#include "game_session.hpp"
#include "mock_platform_service.hpp"
#include <iostream>
int main() {
    platform_demo::MockPlatformService platform;
    const auto init = platform.initialize();
    if (!init.success) { std::cerr << init.message << '\n'; return 1; }
    const auto user = platform.current_user();
    std::cout << "Platform adapter: local mock\n"
              << "User: " << user.display_name
              << " (signed in: " << (user.is_signed_in ? "yes" : "no") << ")\n";
    platform_demo::GameSession session(platform);
    for (int i = 0; i < 5; ++i) { session.collect_signal(); platform.run_callbacks(); }
    const bool submitted = session.submit_current_score("DEMO_HIGH_SCORE");
    std::cout << "Session score: " << session.score() << '\n'
              << "Achievement: " << (session.achievement_reported() ? "accepted by mock" : "not accepted") << '\n'
              << "Leaderboard submission: " << (submitted ? "accepted by mock" : "rejected") << '\n';
    const auto shutdown = platform.shutdown();
    if (!shutdown.success) { std::cerr << shutdown.message << '\n'; return 1; }
    return submitted ? 0 : 1;
}
