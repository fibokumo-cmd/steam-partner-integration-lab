#include "platform_bridge.hpp"

namespace godot {

void PlatformBridge::_bind_methods() {
    ClassDB::bind_method(D_METHOD("get_adapter_name"), &PlatformBridge::get_adapter_name);
    ClassDB::bind_method(D_METHOD("get_current_user"), &PlatformBridge::get_current_user);
    ClassDB::bind_method(D_METHOD("collect_signal"), &PlatformBridge::collect_signal);
    ClassDB::bind_method(D_METHOD("is_achievement_unlocked"), &PlatformBridge::is_achievement_unlocked);
    ClassDB::bind_method(D_METHOD("submit_score", "leaderboard_id"), &PlatformBridge::submit_score);
    ClassDB::bind_method(D_METHOD("get_last_submitted_score"), &PlatformBridge::get_last_submitted_score);
    ClassDB::bind_method(D_METHOD("get_last_leaderboard_id"), &PlatformBridge::get_last_leaderboard_id);
    ClassDB::bind_method(D_METHOD("reset_session"), &PlatformBridge::reset_session);
}

String PlatformBridge::get_adapter_name() const {
    return "Local C++ mock adapter (no live platform connection)";
}

String PlatformBridge::get_current_user() const {
    return "Local Demo Player";
}

int PlatformBridge::collect_signal() {
    ++score;
    if (score >= 5) {
        achievement_unlocked = true;
    }
    return score;
}

bool PlatformBridge::is_achievement_unlocked() const {
    return achievement_unlocked;
}

bool PlatformBridge::submit_score(const StringName &leaderboard_id) {
    if (leaderboard_id.is_empty() || score < 0) {
        return false;
    }
    last_leaderboard_id = String(leaderboard_id);
    last_submitted_score = score;
    return true;
}

int PlatformBridge::get_last_submitted_score() const {
    return last_submitted_score;
}

String PlatformBridge::get_last_leaderboard_id() const {
    return last_leaderboard_id;
}

void PlatformBridge::reset_session() {
    score = 0;
    achievement_unlocked = false;
    last_submitted_score = -1;
    last_leaderboard_id = "";
}

} // namespace godot
