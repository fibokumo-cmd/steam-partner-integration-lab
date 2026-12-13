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
    if (!platform_service || platform_service->state() != platform_demo::PlatformState::Ready) return;

    // Pump backend callbacks before observing the neutral operation snapshot.
    platform_service->run_callbacks();
    if (!achievement_request_pending) return;

    const auto operation = platform_service->achievement_operation();
    if (operation.status == platform_demo::AsyncOperationStatus::Succeeded) {
        achievement_request_pending = false;
        achievement_unlocked = true;
        emit_signal("achievement_unlocked", String(achievement_id));
    } else if (operation.status == platform_demo::AsyncOperationStatus::Failed ||
               operation.status == platform_demo::AsyncOperationStatus::Cancelled) {
        achievement_request_pending = false;
    }
}

void PlatformSession::collect_signal() {
    if (!platform_service || platform_service->state() != platform_demo::PlatformState::Ready) {
        return;
    }

    ++score;
    if (!achievement_unlocked && !achievement_request_pending && score >= achievement_threshold) {
        const auto result = platform_service->unlock_achievement(achievement_id);
        if (result.success) {
            const auto operation = platform_service->achievement_operation();
            achievement_request_pending = operation.status == platform_demo::AsyncOperationStatus::Pending;
            // A synchronous mock completion is still observed through the same
            // confirmation path on the next process frame.
            if (operation.status == platform_demo::AsyncOperationStatus::Succeeded) {
                achievement_request_pending = true;
            }
        }
    }
}

void PlatformSession::reset_session() {
    score = 0;
    // Achievements are persistent platform state. Reset only the local round;
    // preserve confirmed state and any in-flight platform request.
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
        const auto operation = platform_service->achievement_operation();
#ifdef PLATFORM_DEMO_WITH_STEAMWORKS
        String status = String("Steamworks backend initialized; user: ") + String(user.display_name.c_str());
#else
        String status = String("Shared platform service: local mock; user: ") + String(user.display_name.c_str());
#endif
        if (operation.status == platform_demo::AsyncOperationStatus::Pending) {
            status += " | achievement pending: ";
            status += String(operation.message.c_str());
        } else if (operation.status == platform_demo::AsyncOperationStatus::Failed) {
            status += " | achievement failed: ";
            status += String(operation.message.c_str());
        } else if (operation.status == platform_demo::AsyncOperationStatus::Cancelled) {
            status += " | achievement request cancelled: ";
            status += String(operation.message.c_str());
        }
        return status;
    }
#ifdef PLATFORM_DEMO_WITH_STEAMWORKS
    return "Steamworks backend is not ready. Check Steam client, App ID, and account access.";
#else
    return "Shared platform service is not ready.";
#endif
}

} // namespace godot
