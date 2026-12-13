#pragma once

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/variant/string.hpp>

namespace godot {

class PlatformSession : public Node {
    GDCLASS(PlatformSession, Node)

private:
    int score = 0;
    bool achievement_unlocked = false;
    static constexpr int achievement_threshold = 5;

protected:
    static void _bind_methods();

public:
    PlatformSession() = default;
    ~PlatformSession() override = default;

    void collect_signal();
    void reset_session();
    int get_score() const;
    bool is_achievement_unlocked() const;
    String get_platform_status() const;
};

} // namespace godot
