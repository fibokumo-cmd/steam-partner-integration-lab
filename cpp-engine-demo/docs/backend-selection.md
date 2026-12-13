# Platform backend selection

Game/session logic depends only on `IPlatformService`. A factory now creates the selected implementation without requiring game code to include vendor SDK headers.

- `PlatformBackend::Mock` is always available.
- `PlatformBackend::Steamworks` is available only when the optional SDK build is enabled.
- A build without the SDK returns `nullptr` for Steamworks selection rather than silently substituting the mock.

The default CMake build remains SDK-free. With `PLATFORM_DEMO_ENABLE_STEAMWORKS=ON`, the demo and factory are compiled with `PLATFORM_DEMO_WITH_STEAMWORKS` and linked to the optional adapter.

The existing Godot GDExtension still uses its own local mock session; it does not yet instantiate this factory. A future bridge can inject the selected service while preserving the same interface.

Do not commit SDK files, real App IDs, credentials, session tokens, or private partner configuration. Use only authorized development accounts and test applications.
