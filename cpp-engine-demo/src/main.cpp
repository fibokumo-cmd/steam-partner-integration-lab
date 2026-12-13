#include "game_session.hpp"
#include "mock_platform_service.hpp"

#include <iostream>

int main() {
    platform_demo::MockPlatformService platform;
    platform_demo::GameSession session(platform);

    const auto user = platform.current_user();
    std::cout << "Platform adapter: local mock\n"
              << "User: " << user.display_name
              << " (signed in: " << (user.is_signed_in ? "yes" : "no") << ")\n";

    for (int i = 0; i < 5; ++i) session.collect_signal();

    const bool submitted = session.submit_current_score("DEMO_HIGH_SCORE");
    std::cout << "Session score: " << session.score() << '\n'
              << "Achievement event: "
              << (session.achievement_reported() ? "reported" : "not reported") << '\n'
              << "Leaderboard submission: " << (submitted ? "accepted by mock" : "rejected") << '\n';
    return submitted ? 0 : 1;
}
