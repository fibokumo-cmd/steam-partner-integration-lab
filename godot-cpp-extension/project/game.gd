extends Control

const TARGET_SCORE := 5

var platform_session: Object
var score_label: Label
var achievement_label: Label
var status_label: Label
var collect_button: Button
var reset_button: Button
var best_score := 0

func _ready() -> void:
    if not ClassDB.class_exists("PlatformSession"):
        _show_fatal("Native PlatformSession class is not registered. Build the GDExtension first.")
        return

    platform_session = ClassDB.instantiate("PlatformSession")
    if platform_session == null:
        _show_fatal("Could not instantiate the native PlatformSession.")
        return

    add_child(platform_session)
    platform_session.achievement_unlocked.connect(_on_achievement_unlocked)
    _build_interface()
    _refresh()

func _process(_delta: float) -> void:
    # Reflect asynchronous platform confirmation without waiting for another input.
    _refresh()

func _build_interface() -> void:
    var background := ColorRect.new()
    background.color = Color("#101827")
    background.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
    add_child(background)

    var margin := MarginContainer.new()
    margin.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
    margin.add_theme_constant_override("margin_left", 28)
    margin.add_theme_constant_override("margin_top", 28)
    margin.add_theme_constant_override("margin_right", 28)
    margin.add_theme_constant_override("margin_bottom", 28)
    add_child(margin)

    var column := VBoxContainer.new()
    column.add_theme_constant_override("separation", 18)
    column.alignment = BoxContainer.ALIGNMENT_CENTER
    margin.add_child(column)

    var brand := Label.new()
    brand.text = "FIBONACCI  /  PLATFORM LAB"
    brand.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
    brand.add_theme_color_override("font_color", Color("#8bb7ff"))
    brand.add_theme_font_size_override("font_size", 15)
    column.add_child(brand)

    var heading := Label.new()
    heading.text = "SIGNAL SPRINT"
    heading.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
    heading.add_theme_color_override("font_color", Color("#ffffff"))
    heading.add_theme_font_size_override("font_size", 34)
    column.add_child(heading)

    var intro := Label.new()
    intro.text = "Collect five signals to request the local demo achievement. Confirmation is reported by the backend."
    intro.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
    intro.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
    intro.add_theme_color_override("font_color", Color("#b9c4d5"))
    column.add_child(intro)

    score_label = Label.new()
    score_label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
    score_label.add_theme_font_size_override("font_size", 58)
    score_label.add_theme_color_override("font_color", Color("#ffffff"))
    column.add_child(score_label)

    var progress := ProgressBar.new()
    progress.min_value = 0
    progress.max_value = TARGET_SCORE
    progress.show_percentage = false
    progress.custom_minimum_size = Vector2(0, 18)
    progress.name = "Progress"
    column.add_child(progress)

    achievement_label = Label.new()
    achievement_label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
    achievement_label.add_theme_font_size_override("font_size", 17)
    achievement_label.add_theme_color_override("font_color", Color("#f6d58b"))
    column.add_child(achievement_label)

    collect_button = Button.new()
    collect_button.text = "COLLECT SIGNAL"
    collect_button.custom_minimum_size = Vector2(0, 58)
    collect_button.add_theme_font_size_override("font_size", 18)
    collect_button.pressed.connect(_on_collect_pressed)
    column.add_child(collect_button)

    reset_button = Button.new()
    reset_button.text = "RESET SESSION"
    reset_button.custom_minimum_size = Vector2(0, 44)
    reset_button.pressed.connect(_on_reset_pressed)
    column.add_child(reset_button)

    status_label = Label.new()
    status_label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
    status_label.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
    status_label.add_theme_color_override("font_color", Color("#93a4ba"))
    status_label.add_theme_font_size_override("font_size", 12)
    column.add_child(status_label)

    var progress_ref := column.get_node("Progress") as ProgressBar
    progress_ref.value = platform_session.get_score()

func _on_collect_pressed() -> void:
    if platform_session == null:
        return
    platform_session.collect_signal()
    _refresh()

func _on_reset_pressed() -> void:
    if platform_session == null:
        return
    platform_session.reset_session()
    achievement_label.text = "Round reset. Platform achievements remain persistent."
    _refresh()

func _on_achievement_unlocked(achievement_id: String) -> void:
    achievement_label.text = "UNLOCKED  /  " + achievement_id
    print("Local demo achievement unlocked: ", achievement_id)

func _refresh() -> void:
    if platform_session == null or score_label == null:
        return
    var score: int = platform_session.get_score()
    best_score = maxi(best_score, score)
    score_label.text = "%d / %d" % [score, TARGET_SCORE]
    var progress := get_node_or_null("MarginContainer/VBoxContainer/Progress")
    if progress is ProgressBar:
        progress.value = mini(score, TARGET_SCORE)
    if platform_session.is_achievement_unlocked():
        achievement_label.text = "UNLOCKED  /  SIGNAL_COLLECTOR"
        collect_button.disabled = true
        collect_button.text = "ACHIEVEMENT UNLOCKED"
    else:
        achievement_label.text = "Achievement request / progress: %d of %d" % [score, TARGET_SCORE]
        collect_button.disabled = false
        collect_button.text = "COLLECT SIGNAL"
    status_label.text = "%s\nLocal best this run: %d" % [
        platform_session.get_platform_status(), best_score
    ]

func _show_fatal(message: String) -> void:
    var label := Label.new()
    label.text = message
    label.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
    label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
    label.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
    label.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
    add_child(label)
    push_error(message)
