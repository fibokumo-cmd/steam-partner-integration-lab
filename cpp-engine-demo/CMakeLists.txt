cmake_minimum_required(VERSION 3.16)
project(platform_adapter_demo LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(platform_demo
    src/game_session.cpp
    src/mock_platform_service.cpp
)
target_include_directories(platform_demo PUBLIC include)
if(MSVC)
    target_compile_options(platform_demo PRIVATE /W4)
else()
    target_compile_options(platform_demo PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(platform_adapter_demo src/main.cpp)
target_link_libraries(platform_adapter_demo PRIVATE platform_demo)

include(CTest)
if(BUILD_TESTING)
    add_executable(platform_demo_tests tests/game_session_test.cpp)
    target_link_libraries(platform_demo_tests PRIVATE platform_demo)
    add_test(NAME platform_demo_tests COMMAND platform_demo_tests)
endif()
