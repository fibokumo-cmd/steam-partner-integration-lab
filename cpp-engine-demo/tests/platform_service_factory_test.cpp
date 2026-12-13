#include "platform_service_factory.hpp"

#include <cassert>
#include <iostream>

int main() {
    auto mock = platform_demo::create_platform_service(platform_demo::PlatformBackend::Mock);
    assert(mock != nullptr);
    assert(mock->state() == platform_demo::PlatformState::Uninitialized);
    assert(mock->initialize().success);
    assert(mock->current_user().is_signed_in);
    mock->run_callbacks();
    assert(mock->shutdown().success);
#ifndef PLATFORM_DEMO_WITH_STEAMWORKS
    auto unavailable = platform_demo::create_platform_service(platform_demo::PlatformBackend::Steamworks);
    assert(unavailable == nullptr);
#endif
    std::cout << "Platform backend factory tests passed.\n";
    return 0;
}
