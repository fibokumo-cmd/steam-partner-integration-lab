#include "game_session.hpp"
namespace platform_demo {
GameSession::GameSession(IPlatformService& platform, int threshold)
    : platform_(platform), achievement_threshold_(threshold > 0 ? threshold : 1) {}
void GameSession::collect_signal() {
    ++score_;
    if (!achievement_reported_ && score_ >= achievement_threshold_) {
        achievement_reported_ = platform_.unlock_achievement("SIGNAL_COLLECTOR").success;
    }
}
bool GameSession::submit_current_score(const std::string& id) {
    return platform_.submit_score(id, score_).success;
}
int GameSession::score() const { return score_; }
bool GameSession::achievement_reported() const { return achievement_reported_; }
} // namespace platform_demo
