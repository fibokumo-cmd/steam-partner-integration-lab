extends Node

var platform_session
var achievement_events := 0

func _ready() -> void:
    if not ClassDB.class_exists("PlatformSession"):
        push_error("SMOKE TEST FAILED: PlatformSession class is not registered.")
        get_tree().quit(1)
        return
    platform_session = ClassDB.instantiate("PlatformSession")
    if platform_session == null:
        push_error("SMOKE TEST FAILED: Could not instantiate PlatformSession.")
        get_tree().quit(1)
        return
    add_child(platform_session)
    platform_session.achievement_unlocked.connect(_on_achievement_unlocked)
    var status: String = platform_session.get_platform_status()
    print("Native extension loaded: ", status)
    if not status.contains("Shared platform service: local mock"):
        push_error("SMOKE TEST FAILED: Unexpected platform status.")
        get_tree().quit(1)
        return
    for _i in range(5):
        platform_session.collect_signal()
    # Wait for the native node's _process callback to observe the completed
    # operation and emit its signal. The scene-tree coroutine may resume before
    # sibling/child process callbacks in the first frame.
    for _frame in range(5):
        if achievement_events == 1 and platform_session.is_achievement_unlocked():
            break
        await get_tree().process_frame
    var final_score: int = platform_session.get_score()
    var unlocked: bool = platform_session.is_achievement_unlocked()
    print("Native C++ score: ", final_score)
    print("Confirmed mock achievement events: ", achievement_events)
    if final_score != 5 or not unlocked or achievement_events != 1:
        push_error("SMOKE TEST FAILED: Native state or confirmed signal result was incorrect.")
        get_tree().quit(1)
        return
    print("GDEXTENSION_SMOKE_TEST_PASS")
    get_tree().quit(0)

func _on_achievement_unlocked(achievement_id: String) -> void:
    achievement_events += 1
    print("Confirmed mock achievement event: ", achievement_id)
    if achievement_id != "SIGNAL_COLLECTOR":
        push_error("SMOKE TEST FAILED: Unexpected achievement identifier.")
