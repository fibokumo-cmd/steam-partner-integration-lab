#include "platform_service.hpp"

#include <utility>

namespace platform_demo {

PlatformResult PlatformResult::ok(std::string message) {
    return {true, PlatformError::None, std::move(message)};
}

PlatformResult PlatformResult::fail(PlatformError error, std::string message) {
    return {false, error, std::move(message)};
}

} // namespace platform_demo
