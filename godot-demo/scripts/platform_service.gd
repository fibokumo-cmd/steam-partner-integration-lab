extends Node
## Small adapter contract for platform services.
## Replace this implementation with an authorized SDK-backed adapter
## when a real platform integration is available.

signal user_ready(display_name: String)
signal achievement_unlocked(achievement_id: String)
signal stat_updated(stat_name: String, value: int)
signal score_submitted(score: int)

func initialize() -> void:
	push_warning("PlatformService is an interface placeholder; use a concrete adapter.")

func unlock_achievement(_achievement_id: String) -> void:
	push_warning("Achievement unlock is not implemented by the base adapter.")

func submit_stat(_stat_name: String, _value: int) -> void:
	push_warning("Stat submission is not implemented by the base adapter.")

func submit_score(_score: int) -> void:
	push_warning("Score submission is not implemented by the base adapter.")
