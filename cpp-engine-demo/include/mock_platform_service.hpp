#pragma once
#include "platform_service.hpp"
#include <string>
#include <vector>
namespace platform_demo {
class MockPlatformService final : public IPlatformService {
public:
    PlatformResult initialize() override;
    void run_callbacks() override;
    PlatformResult shutdown() override;
    PlatformState state() const override;
    PlatformUser current_user() const override;
    PlatformResult unlock_achievement(const std::string& achievement_id) override;
    AsyncOperationSnapshot achievement_operation() const override;
    PlatformResult submit_score(const std::string& leaderboard_id, int score) override;
    const std::vector<std::string>& unlocked_achievements() const;
    int last_submitted_score() const;
    const std::string& last_leaderboard_id() const;
    int callbacks_pumped() const;
private:
    PlatformState state_{PlatformState::Uninitialized};
    PlatformUser user_{"Local Demo Player", true};
    std::vector<std::string> unlocked_achievements_;
    AsyncOperation achievement_operation_;
    int last_submitted_score_{-1};
    std::string last_leaderboard_id_;
    int callbacks_pumped_{0};
};
} // namespace platform_demo
