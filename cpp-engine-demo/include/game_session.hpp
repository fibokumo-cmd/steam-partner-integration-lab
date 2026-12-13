#pragma once

#include "platform_service.hpp"

#include <string>

namespace platform_demo {

class GameSession {
public:
    explicit GameSession(IPlatformService& platform, int achievement_threshold = 5);

    void collect_signal();
    bool submit_current_score(const std::string& leaderboard_id);
    int score() const;
    bool achievement_reported() const;

private:
    IPlatformService& platform_;
    int achievement_threshold_;
    int score_{0};
    bool achievement_reported_{false};
};

} // namespace platform_demo
