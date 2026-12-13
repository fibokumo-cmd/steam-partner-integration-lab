extends Node

var platform_session

func _ready() -> void:
    if not ClassDB.class_exists("PlatformSession"):
        push_error("PlatformSession class is not registered. Build the GDExtension first.")
        return

    platform_session = ClassDB.instantiate("PlatformSession")
    add_child(platform_session)
    platform_session.achievement_unlocked.connect(_on_achievement_unlocked)

    print("Native extension loaded: ", platform_session.get_platform_status())
    for _i in range(5):
        platform_session.collect_signal()
    print("Native C++ score: ", platform_session.get_score())

func _on_achievement_unlocked(achievement_id: String) -> void:
    print("Mock achievement event: ", achievement_id)
