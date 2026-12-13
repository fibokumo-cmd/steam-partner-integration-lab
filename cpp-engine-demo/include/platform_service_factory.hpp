#pragma once

#include "platform_service.hpp"

#include <memory>

namespace platform_demo {

enum class PlatformBackend {
    Mock,
    Steamworks
};

// Creates the selected backend. Steamworks is available only in builds that
// explicitly enable PLATFORM_DEMO_ENABLE_STEAMWORKS.
std::unique_ptr<IPlatformService> create_platform_service(PlatformBackend backend);

} // namespace platform_demo
