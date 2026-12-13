#pragma once

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/string_name.hpp>

namespace godot {

class PlatformBridge : public RefCounted {
    GDCLASS(PlatformBridge, RefCounted)

private:
    int score = 0;
    bool achievement_unlocked = false;
    int last_submitted_score = -1;
    String last_leaderboard_id;

protected:
    static void _bind_methods();

public:
    PlatformBridge() = default;

    String get_adapter_name() const;
    String get_current_user() const;
    int collect_signal();
    bool is_achievement_unlocked() const;
    bool submit_score(const StringName &leaderboard_id);
    int get_last_submitted_score() const;
    String get_last_leaderboard_id() const;
    void reset_session();
};

} // namespace godot
