#pragma once

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/variant/string.hpp>

#include <godot_cpp/core/class_db.hpp>

#include <vector>

namespace godot {

// Native GDExtension node. This implementation is deliberately local-only;
// replace the adapter internals only when integrating an authorized SDK.
class PlatformBridge : public Node {
    GDCLASS(PlatformBridge, Node)

private:
    int submitted_score = -1;
    String last_leaderboard;
    std::vector<String> achievements;

protected:
    static void _bind_methods();

public:
    PlatformBridge() = default;
    ~PlatformBridge() override = default;

    String get_demo_user() const;
    bool unlock_demo_achievement(const String &achievement_id);
    bool submit_demo_score(const String &leaderboard_id, int score);
    int get_last_submitted_score() const;
};

} // namespace godot
