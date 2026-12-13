#include "mock_platform_service.hpp"

namespace platform_demo {

PlatformUser MockPlatformService::current_user() const {
    return user_;
}

bool MockPlatformService::unlock_achievement(const std::string& achievement_id) {
    if (achievement_id.empty()) return false;
    for (const auto& existing : unlocked_achievements_) {
        if (existing == achievement_id) return true;
    }
    unlocked_achievements_.push_back(achievement_id);
    return true;
}

bool MockPlatformService::submit_score(const std::string& leaderboard_id, int score) {
    if (leaderboard_id.empty() || score < 0) return false;
    last_leaderboard_id_ = leaderboard_id;
    last_submitted_score_ = score;
    return true;
}

const std::vector<std::string>& MockPlatformService::unlocked_achievements() const {
    return unlocked_achievements_;
}

int MockPlatformService::last_submitted_score() const {
    return last_submitted_score_;
}

const std::string& MockPlatformService::last_leaderboard_id() const {
    return last_leaderboard_id_;
}

} // namespace platform_demo
