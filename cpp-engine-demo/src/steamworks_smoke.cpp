#include "steamworks_platform_service.hpp"

#include <iostream>

int main() {
    platform_demo::SteamworksPlatformService platform;
    const auto initialized = platform.initialize();
    if (!initialized.success) {
        std::cerr << initialized.message << '\n';
        return 1;
    }

    const auto user = platform.current_user();
    std::cout << "Steamworks initialized. Local user available: "
              << (user.is_signed_in ? "yes" : "no") << '\n';
    if (user.is_signed_in) {
        std::cout << "Persona: " << user.display_name << '\n';
    }

    // A real game calls this continuously from its main/update loop.
    platform.run_callbacks();
    const auto stopped = platform.shutdown();
    if (!stopped.success) {
        std::cerr << stopped.message << '\n';
        return 1;
    }
    std::cout << "Steamworks shutdown completed.\n";
    return 0;
}
