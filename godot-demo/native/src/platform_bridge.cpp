#include "platform_bridge.hpp"

#include <godot_cpp/variant/utility_functions.hpp>

namespace godot {

void PlatformBridge::_bind_methods() {
    ClassDB::bind_method(D_METHOD("get_demo_user"), &PlatformBridge::get_demo_user);
    ClassDB::bind_method(D_METHOD("unlock_demo_achievement", "achievement_id"),
            &PlatformBridge::unlock_demo_achievement);
    ClassDB::bind_method(D_METHOD("submit_demo_score", "leaderboard_id", "score"),
            &PlatformBridge::submit_demo_score);
    ClassDB::bind_method(D_METHOD("get_last_submitted_score"),
            &PlatformBridge::get_last_submitted_score);

    ADD_SIGNAL(MethodInfo("demo_achievement_unlocked",
            PropertyInfo(Variant::STRING, "achievement_id")));
    ADD_SIGNAL(MethodInfo("demo_score_submitted",
            PropertyInfo(Variant::STRING, "leaderboard_id"),
            PropertyInfo(Variant::INT, "score")));
}

String PlatformBridge::get_demo_user() const {
    return "Local Native Demo Player";
}

bool PlatformBridge::unlock_demo_achievement(const String &achievement_id) {
    if (achievement_id.is_empty()) {
        UtilityFunctions::push_warning("Achievement ID must not be empty.");
        return false;
    }

    for (const String &existing : achievements) {
        if (existing == achievement_id) {
            return true;
        }
    }

    achievements.push_back(achievement_id);
    emit_signal("demo_achievement_unlocked", achievement_id);
    return true;
}

bool PlatformBridge::submit_demo_score(const String &leaderboard_id, int score) {
    if (leaderboard_id.is_empty() || score < 0) {
        UtilityFunctions::push_warning("Leaderboard ID must be set and score must be non-negative.");
        return false;
    }

    last_leaderboard = leaderboard_id;
    submitted_score = score;
    emit_signal("demo_score_submitted", leaderboard_id, score);
    return true;
}

int PlatformBridge::get_last_submitted_score() const {
    return submitted_score;
}

} // namespace godot
