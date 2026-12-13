extends "res://scripts/platform_service.gd"
## Local-only mock adapter. No account, network, or platform SDK is contacted.

var _unlocked_achievements: Dictionary = {}

func initialize() -> void:
	user_ready.emit("Demo Player")

func unlock_achievement(achievement_id: String) -> void:
	if _unlocked_achievements.has(achievement_id):
		return
	_unlocked_achievements[achievement_id] = true
	achievement_unlocked.emit(achievement_id)

func submit_stat(stat_name: String, value: int) -> void:
	stat_updated.emit(stat_name, value)

func submit_score(score: int) -> void:
	score_submitted.emit(score)
