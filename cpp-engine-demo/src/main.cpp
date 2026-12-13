#include "game_session.hpp"
#include "platform_service_factory.hpp"

#include <iostream>

int main() {
#ifdef PLATFORM_DEMO_WITH_STEAMWORKS
    constexpr auto backend = platform_demo::PlatformBackend::Steamworks;
    constexpr const char* backend_name = "Steamworks SDK";
#else
    constexpr auto backend = platform_demo::PlatformBackend::Mock;
    constexpr const char* backend_name = "local mock";
#endif

    auto platform = platform_demo::create_platform_service(backend);
    if (!platform) {
        std::cerr << "Requested platform backend is unavailable in this build.\n";
        return 2;
    }

    const auto init = platform->initialize();
    if (!init.success) { std::cerr << init.message << '\n'; return 1; }

    const auto user = platform->current_user();
    std::cout << "Platform adapter: " << backend_name << '\n'
              << "User: " << user.display_name
              << " (available: " << (user.is_signed_in ? "yes" : "no") << ")\n";

    platform_demo::GameSession session(*platform);
    for (int i = 0; i < 5; ++i) {
        session.collect_signal();
        platform->run_callbacks();
    }

    const bool submitted = session.submit_current_score("DEMO_HIGH_SCORE");
    std::cout << "Session score: " << session.score() << '\n'
              << "Achievement request: " << (session.achievement_reported() ? "accepted" : "not accepted") << '\n'
              << "Leaderboard request: " << (submitted ? "accepted" : "rejected") << '\n';

    const auto shutdown = platform->shutdown();
    if (!shutdown.success) { std::cerr << shutdown.message << '\n'; return 1; }
    return submitted ? 0 : 1;
}
