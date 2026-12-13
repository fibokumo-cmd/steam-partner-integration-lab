extends Control

var platform_bridge: PlatformBridge

@onready var status_label: Label = $Panel/VBox/Status
@onready var score_label: Label = $Panel/VBox/Score

var score := 0

func _ready() -> void:
    platform_bridge = PlatformBridge.new()
    add_child(platform_bridge)
    platform_bridge.demo_achievement_unlocked.connect(_on_achievement_unlocked)
    platform_bridge.demo_score_submitted.connect(_on_score_submitted)
    status_label.text = "Native C++ extension loaded. Demo user: %s" % platform_bridge.get_demo_user()
    _refresh_score()

func _on_collect_pressed() -> void:
    score += 1
    _refresh_score()
    if score == 5:
        platform_bridge.unlock_demo_achievement("SIGNAL_COLLECTOR")

func _on_submit_pressed() -> void:
    var accepted := platform_bridge.submit_demo_score("NATIVE_DEMO_BOARD", score)
    if not accepted:
        status_label.text = "Mock adapter rejected the score."

func _on_reset_pressed() -> void:
    score = 0
    _refresh_score()
    status_label.text = "Session reset. Native C++ adapter remains loaded."

func _on_achievement_unlocked(achievement_id: String) -> void:
    status_label.text = "C++ signal: achievement event '%s'." % achievement_id

func _on_score_submitted(leaderboard_id: String, submitted: int) -> void:
    status_label.text = "C++ signal: submitted %d to %s (local mock)." % [submitted, leaderboard_id]

func _refresh_score() -> void:
    score_label.text = "Score: %d" % score
