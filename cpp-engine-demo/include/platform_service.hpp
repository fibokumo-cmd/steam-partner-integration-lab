#pragma once

#include <string>

namespace platform_demo {

struct PlatformUser {
    std::string display_name;
    bool is_signed_in{false};
};

// Engine-facing contract. A real platform SDK adapter would implement this
// interface; this repository intentionally ships only a local mock.
class IPlatformService {
public:
    virtual ~IPlatformService() = default;
    virtual PlatformUser current_user() const = 0;
    virtual bool unlock_achievement(const std::string& achievement_id) = 0;
    virtual bool submit_score(const std::string& leaderboard_id, int score) = 0;
};

} // namespace platform_demo
