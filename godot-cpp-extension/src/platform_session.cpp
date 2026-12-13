#include "platform_session.hpp"

#include <godot_cpp/core/class_db.hpp>

namespace godot {

PlatformSession::PlatformSession()
#ifdef PLATFORM_DEMO_WITH_STEAMWORKS
    : platform_service(platform_demo::create_platform_service(platform_demo::PlatformBackend::Steamworks)) {
#else
    : platform_service(platform_demo::create_platform_service(platform_demo::PlatformBackend::Mock)) {
#endif
    set_process(true);
    if (platform_service) {
        platform_service->initialize();
    }
}

PlatformSession::~PlatformSession() {
    if (platform_service) {
        platform_service->shutdown();
    }
}

void PlatformSession::_bind_methods() {
    ClassDB::bind_method(D_METHOD("collect_signal"), &PlatformSession::collect_signal);
    ClassDB::bind_method(D_METHOD("reset_session"), &PlatformSession::reset_session);
    ClassDB::bind_method(D_METHOD("get_score"), &PlatformSession::get_score);
    ClassDB::bind_method(D_METHOD("is_achievement_unlocked"), &PlatformSession::is_achievement_unlocked);
    ClassDB::bind_method(D_METHOD("get_platform_status"), &PlatformSession::get_platform_status);
    ADD_SIGNAL(MethodInfo("achievement_unlocked", PropertyInfo(Variant::STRING, "achievement_id")));
}

void PlatformSession::_process(double delta) {
    (void)delta;
    if (platform_service && platform_service->state() == platform_demo::PlatformState::Ready) {
        // Steamworks asynchronous callbacks must be pumped continuously, not
        // only when the player presses a gameplay button.
        platform_service->run_callbacks();
    }
}

void PlatformSession::collect_signal() {
    if (!platform_service || platform_service->state() != platform_demo::PlatformState::Ready) {
        return;
    }

    ++score;
    if (!achievement_unlocked && score >= achievement_threshold) {
        const auto result = platform_service->unlock_achievement(achievement_id);
        if (result.success) {
            achievement_unlocked = true;
            emit_signal("achievement_unlocked", String(achievement_id));
        }
    }

}

void PlatformSession::reset_session() {
    score = 0;
    // A platform achievement is persistent in the backend. Resetting this
    // local demo round must not imply that an already-unlocked achievement
    // has been revoked remotely.
    achievement_unlocked = false;
}

int PlatformSession::get_score() const {
    return score;
}

bool PlatformSession::is_achievement_unlocked() const {
    return achievement_unlocked;
}

String PlatformSession::get_platform_status() const {
    if (!platform_service) {
        return "Platform service factory returned no backend.";
    }
    if (platform_service->state() == platform_demo::PlatformState::Ready) {
        const auto user = platform_service->current_user();
#ifdef PLATFORM_DEMO_WITH_STEAMWORKS
        return String("Steamworks backend initialized; user: ") +
            String(user.display_name.c_str());
#else
        return String("Shared platform service: local mock; user: ") +
            String(user.display_name.c_str());
#endif
    }
#ifdef PLATFORM_DEMO_WITH_STEAMWORKS
    return "Steamworks backend is not ready. Check Steam client, App ID, and account access.";
#else
    return "Shared platform service is not ready.";
#endif
}

} // namespace godot
