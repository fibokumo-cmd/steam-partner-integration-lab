extends Node

func _ready() -> void:
    var bridge := PlatformBridge.new()
    print("Adapter: ", bridge.get_adapter_name())
    print("User: ", bridge.get_current_user())

    for _i in range(5):
        bridge.collect_signal()

    print("Achievement event: ", bridge.is_achievement_unlocked())
    print("Score submission accepted by local mock: ", bridge.submit_score("DEMO_BOARD"))
    print("Submitted score: ", bridge.get_last_submitted_score())
    print("Leaderboard: ", bridge.get_last_leaderboard_id())
