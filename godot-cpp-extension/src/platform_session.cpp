#include "platform_session.hpp"

#include <godot_cpp/core/class_db.hpp>

namespace godot {

void PlatformSession::_bind_methods() {
    ClassDB::bind_method(D_METHOD("collect_signal"), &PlatformSession::collect_signal);
    ClassDB::bind_method(D_METHOD("reset_session"), &PlatformSession::reset_session);
    ClassDB::bind_method(D_METHOD("get_score"), &PlatformSession::get_score);
    ClassDB::bind_method(D_METHOD("is_achievement_unlocked"), &PlatformSession::is_achievement_unlocked);
    ClassDB::bind_method(D_METHOD("get_platform_status"), &PlatformSession::get_platform_status);
    ADD_SIGNAL(MethodInfo("achievement_unlocked", PropertyInfo(Variant::STRING, "achievement_id")));
}

void PlatformSession::collect_signal() {
    ++score;
    if (!achievement_unlocked && score >= achievement_threshold) {
        achievement_unlocked = true;
        emit_signal("achievement_unlocked", String("SIGNAL_COLLECTOR"));
    }
}

void PlatformSession::reset_session() {
    score = 0;
    achievement_unlocked = false;
}

int PlatformSession::get_score() const {
    return score;
}

bool PlatformSession::is_achievement_unlocked() const {
    return achievement_unlocked;
}

String PlatformSession::get_platform_status() const {
    return "Local C++ GDExtension mock; no live platform connection.";
}

} // namespace godot
