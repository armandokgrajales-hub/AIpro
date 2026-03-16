cmake_minimum_required(VERSION 3.21)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

project(ProAI VERSION 1.0.0)

# Windows x64 + RelWithDebInfo for crash debugging
if(WIN32)
    set(CMAKE_GENERATOR_PLATFORM x64)
endif()

if(NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "GEODE_SDK environment variable not set")
endif()

add_subdirectory($ENV{GEODE_SDK} ${CMAKE_CURRENT_BINARY_DIR}/geode)

add_library(${PROJECT_NAME} SHARED
    src/main.cpp
    src/AIEngine.cpp
    src/Humanizer.cpp
    src/Pathfinder.cpp
    src/AIUI.cpp
)

target_include_directories(${PROJECT_NAME} PRIVATE
    src/
    $ENV{GEODE_SDK}/loader/include
)

setup_geode_mod(${PROJECT_NAME})
