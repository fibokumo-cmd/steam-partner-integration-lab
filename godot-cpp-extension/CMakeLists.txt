cmake_minimum_required(VERSION 3.22)
project(fibonacci_platform_extension LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

include(FetchContent)
FetchContent_Declare(
    godot_cpp
    GIT_REPOSITORY https://github.com/godotengine/godot-cpp.git
    GIT_TAG godot-4.3-stable
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(godot_cpp)

add_library(fibonacci_platform_extension SHARED
    src/register_types.cpp
    src/platform_bridge.cpp
)
target_include_directories(fibonacci_platform_extension PRIVATE src)
target_link_libraries(fibonacci_platform_extension PRIVATE godot-cpp)

set_target_properties(fibonacci_platform_extension PROPERTIES
    PREFIX ""
    OUTPUT_NAME "fibonacci_platform_extension"
)
