#pragma once

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/variant/string.hpp>

#include <memory>

#include "achievement_confirmation.hpp"
#include "platform_service_factory.hpp"

namespace godot {

class PlatformSession : public Node {
    GDCLASS(PlatformSession, Node)

private:
    int score = 0;
    platform_demo::AchievementConfirmation achievement_confirmation;
    static constexpr int achievement_threshold = 5;
    static constexpr const char* achievement_id = "SIGNAL_COLLECTOR";
    std::unique_ptr<platform_demo::IPlatformService> platform_service;

protected:
    static void _bind_methods();

public:
    PlatformSession();
    ~PlatformSession() override;

    void _process(double delta) override;
    void collect_signal();
    void reset_session();
    int get_score() const;
    bool is_achievement_unlocked() const;
    String get_platform_status() const;
};

} // namespace godot
