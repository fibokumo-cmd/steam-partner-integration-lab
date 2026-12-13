cmake_minimum_required(VERSION 3.16)
project(steam_support_diagnostics LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(steam_support_diagnostics src/main.cpp)

if(MSVC)
    target_compile_options(steam_support_diagnostics PRIVATE /W4)
else()
    target_compile_options(steam_support_diagnostics PRIVATE -Wall -Wextra -Wpedantic)
endif()
