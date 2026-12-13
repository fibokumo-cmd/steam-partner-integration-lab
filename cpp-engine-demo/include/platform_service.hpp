#pragma once

#include <string>

namespace platform_demo {

enum class PlatformState {
    Uninitialized,
    Initializing,
    Ready,
    ShuttingDown,
    Failed
};

enum class PlatformError {
    None,
    NotInitialized,
    UserUnavailable,
    InvalidArgument,
    BackendRejected
};

struct PlatformResult {
    bool success{false};
    PlatformError error{PlatformError::None};
    std::string message;

    static PlatformResult ok(std::string message = {});
    static PlatformResult fail(PlatformError error, std::string message);
};

struct PlatformUser {
    std::string display_name;
    bool is_signed_in{false};
};

// Lifecycle and operations are deliberately SDK-agnostic. A concrete adapter
// owns SDK initialization, callback pumping, and shutdown for its target.
class IPlatformService {
public:
    virtual ~IPlatformService() = default;
    virtual PlatformResult initialize() = 0;
    virtual void run_callbacks() = 0;
    virtual PlatformResult shutdown() = 0;
    virtual PlatformState state() const = 0;
    virtual PlatformUser current_user() const = 0;
    virtual PlatformResult unlock_achievement(const std::string& achievement_id) = 0;
    virtual PlatformResult submit_score(const std::string& leaderboard_id, int score) = 0;
};

} // namespace platform_demo
