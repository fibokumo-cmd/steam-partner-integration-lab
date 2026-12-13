#pragma once

#include "platform_service.hpp"

#include <string>
#include <vector>

namespace platform_demo {

class MockPlatformService final : public IPlatformService {
public:
    PlatformUser current_user() const override;
    bool unlock_achievement(const std::string& achievement_id) override;
    bool submit_score(const std::string& leaderboard_id, int score) override;

    const std::vector<std::string>& unlocked_achievements() const;
    int last_submitted_score() const;
    const std::string& last_leaderboard_id() const;

private:
    PlatformUser user_{"Local Demo Player", true};
    std::vector<std::string> unlocked_achievements_;
    int last_submitted_score_{-1};
    std::string last_leaderboard_id_;
};

} // namespace platform_demo
