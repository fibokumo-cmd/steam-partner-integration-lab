#include "mock_platform_service.hpp"
#include <algorithm>
namespace platform_demo {
PlatformResult MockPlatformService::initialize() {
    if (state_ == PlatformState::Ready) return PlatformResult::ok("Mock platform already initialized.");
    if (state_ != PlatformState::Uninitialized) return PlatformResult::fail(PlatformError::BackendRejected, "Invalid mock platform lifecycle transition.");
    state_ = PlatformState::Initializing;
    state_ = PlatformState::Ready;
    return PlatformResult::ok("Local mock platform initialized.");
}
void MockPlatformService::run_callbacks() {
    if (state_ == PlatformState::Ready) ++callbacks_pumped_;
}
PlatformResult MockPlatformService::shutdown() {
    if (state_ == PlatformState::Uninitialized) return PlatformResult::ok("Mock platform already shut down.");
    if (state_ != PlatformState::Ready) return PlatformResult::fail(PlatformError::BackendRejected, "Cannot shut down from the current mock state.");
    state_ = PlatformState::ShuttingDown;
    state_ = PlatformState::Uninitialized;
    return PlatformResult::ok("Local mock platform shut down.");
}
PlatformState MockPlatformService::state() const { return state_; }
PlatformUser MockPlatformService::current_user() const {
    if (state_ != PlatformState::Ready) return {"", false};
    return user_;
}
PlatformResult MockPlatformService::unlock_achievement(const std::string& id) {
    if (state_ != PlatformState::Ready) return PlatformResult::fail(PlatformError::NotInitialized, "Platform service is not initialized.");
    if (id.empty()) return PlatformResult::fail(PlatformError::InvalidArgument, "Achievement identifier cannot be empty.");
    if (!user_.is_signed_in) return PlatformResult::fail(PlatformError::UserUnavailable, "No signed-in platform user is available.");
    if (achievement_operation_.snapshot().status == AsyncOperationStatus::Pending)
        return PlatformResult::fail(PlatformError::BackendRejected, "An achievement request is already pending.");
    if (achievement_operation_.snapshot().status != AsyncOperationStatus::Idle)
        achievement_operation_.reset();
    if (!achievement_operation_.begin(id, "Local mock achievement request pending."))
        return PlatformResult::fail(PlatformError::BackendRejected, "Could not begin achievement operation.");
    if (std::find(unlocked_achievements_.begin(), unlocked_achievements_.end(), id) == unlocked_achievements_.end())
        unlocked_achievements_.push_back(id);
    achievement_operation_.complete(true, "Local mock confirmed achievement unlock.");
    return PlatformResult::ok("Local mock accepted and immediately confirmed the achievement.");
}
AsyncOperationSnapshot MockPlatformService::achievement_operation() const {
    return achievement_operation_.snapshot();
}
PlatformResult MockPlatformService::submit_score(const std::string& id, int score) {
    if (state_ != PlatformState::Ready) return PlatformResult::fail(PlatformError::NotInitialized, "Platform service is not initialized.");
    if (id.empty() || score < 0) return PlatformResult::fail(PlatformError::InvalidArgument, "Leaderboard identifier and non-negative score are required.");
    if (!user_.is_signed_in) return PlatformResult::fail(PlatformError::UserUnavailable, "No signed-in platform user is available.");
    last_leaderboard_id_ = id;
    last_submitted_score_ = score;
    return PlatformResult::ok("Score accepted by local mock.");
}
const std::vector<std::string>& MockPlatformService::unlocked_achievements() const { return unlocked_achievements_; }
int MockPlatformService::last_submitted_score() const { return last_submitted_score_; }
const std::string& MockPlatformService::last_leaderboard_id() const { return last_leaderboard_id_; }
int MockPlatformService::callbacks_pumped() const { return callbacks_pumped_; }
} // namespace platform_demo
