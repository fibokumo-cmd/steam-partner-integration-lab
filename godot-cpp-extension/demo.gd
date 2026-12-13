extends Node

# Attach this script to a Node in a Godot 4.3 project after building the
# extension and placing the library in godot-cpp-extension/bin/.
func _ready() -> void:
    var bridge := PlatformBridge.new()
    add_child(bridge)

    bridge.achievement_reported.connect(_on_achievement_reported)
    bridge.score_submitted.connect(_on_score_submitted)

    print("Adapter: ", bridge.get_adapter_name())
    bridge.report_achievement("SIGNAL_COLLECTOR")
    bridge.submit_score("DEMO_HIGH_SCORE", 125)


func _on_achievement_reported(achievement_id: String) -> void:
    print("Observed achievement event: ", achievement_id)


func _on_score_submitted(leaderboard_id: String, score: int) -> void:
    print("Observed score event: ", leaderboard_id, " / ", score)
