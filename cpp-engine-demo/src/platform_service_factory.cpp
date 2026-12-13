#include "platform_service_factory.hpp"

#include "mock_platform_service.hpp"

#ifdef PLATFORM_DEMO_WITH_STEAMWORKS
#include "steamworks_platform_service.hpp"
#endif

namespace platform_demo {

std::unique_ptr<IPlatformService> create_platform_service(PlatformBackend backend) {
    if (backend == PlatformBackend::Mock) {
        return std::make_unique<MockPlatformService>();
    }

#ifdef PLATFORM_DEMO_WITH_STEAMWORKS
    if (backend == PlatformBackend::Steamworks) {
        return std::make_unique<SteamworksPlatformService>();
    }
#else
    (void)backend;
#endif

    return nullptr;
}

} // namespace platform_demo
