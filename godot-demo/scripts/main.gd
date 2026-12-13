extends Control

const MockPlatformService = preload("res://scripts/mock_platform_service.gd")
const TARGET_SCORE := 5
const ACHIEVEMENT_ID := "SIGNAL_COLLECTOR"

var _score := 0
var _platform: Node
var _player_label: Label
var _score_label: Label
var _status_label: Label
var _achievement_label: Label

func _ready() -> void:
	_build_interface()
	_connect_platform_adapter()

func _build_interface() -> void:
	var margin := MarginContainer.new()
	margin.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	margin.add_theme_constant_override("margin_left", 32)
	margin.add_theme_constant_override("margin_top", 28)
	margin.add_theme_constant_override("margin_right", 32)
	margin.add_theme_constant_override("margin_bottom", 28)
	add_child(margin)

	var layout := VBoxContainer.new()
	layout.add_theme_constant_override("separation", 14)
	margin.add_child(layout)

	var title := Label.new()
	title.text = "Platform Integration Demo"
	title.add_theme_font_size_override("font_size", 30)
	layout.add_child(title)

	var description := Label.new()
	description.text = "Collect five signals, unlock a demo achievement, and submit a score."
	layout.add_child(description)

	_player_label = Label.new()
	_player_label.text = "Player: connecting to local mock..."
	layout.add_child(_player_label)

	_score_label = Label.new()
	_score_label.add_theme_font_size_override("font_size", 24)
	layout.add_child(_score_label)

	var collect_button := Button.new()
	collect_button.text = "Collect signal"
	collect_button.pressed.connect(_on_collect_pressed)
	layout.add_child(collect_button)

	var submit_button := Button.new()
	submit_button.text = "Submit demo score"
	submit_button.pressed.connect(_on_submit_pressed)
	layout.add_child(submit_button)

	var reset_button := Button.new()
	reset_button.text = "Reset session"
	reset_button.pressed.connect(_on_reset_pressed)
	layout.add_child(reset_button)

	_achievement_label = Label.new()
	_achievement_label.text = "Achievement: not yet unlocked"
	layout.add_child(_achievement_label)

	_status_label = Label.new()
	_status_label.text = "Platform status: waiting"
	_status_label.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	layout.add_child(_status_label)

	var note := Label.new()
	note.text = "DEMO MODE — all platform responses are local mock events. No Steamworks SDK or online service is used."
	note.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	layout.add_child(note)

	_update_score_display()

func _connect_platform_adapter() -> void:
	_platform = MockPlatformService.new()
	add_child(_platform)
	_platform.user_ready.connect(_on_user_ready)
	_platform.achievement_unlocked.connect(_on_achievement_unlocked)
	_platform.stat_updated.connect(_on_stat_updated)
	_platform.score_submitted.connect(_on_score_submitted)
	_platform.initialize()

func _on_collect_pressed() -> void:
	_score += 1
	_update_score_display()
	_platform.submit_stat("signals_collected", _score)
	_status_label.text = "Platform status: local stat event emitted."
	if _score >= TARGET_SCORE:
		_platform.unlock_achievement(ACHIEVEMENT_ID)

func _on_submit_pressed() -> void:
	_platform.submit_score(_score)

func _on_reset_pressed() -> void:
	_score = 0
	_achievement_label.text = "Achievement: not yet unlocked"
	_update_score_display()
	_platform.submit_stat("signals_collected", _score)
	_status_label.text = "Platform status: local session reset."

func _on_user_ready(display_name: String) -> void:
	_player_label.text = "Player: " + display_name + " (mock profile)"

func _on_achievement_unlocked(achievement_id: String) -> void:
	_achievement_label.text = "Achievement unlocked: " + achievement_id
	_status_label.text = "Platform status: mock achievement event received."

func _on_stat_updated(stat_name: String, value: int) -> void:
	_status_label.text = "Platform status: %s = %d (mock event)." % [stat_name, value]

func _on_score_submitted(score: int) -> void:
	_status_label.text = "Platform status: score %d submitted to local mock adapter." % score

func _update_score_display() -> void:
	_score_label.text = "Signals collected: %d / %d" % [_score, TARGET_SCORE]
