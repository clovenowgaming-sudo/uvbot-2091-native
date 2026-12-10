cmake_minimum_required(VERSION 3.21)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if ("${CMAKE_SYSTEM_NAME}" STREQUAL "iOS" OR IOS)
    set(CMAKE_OSX_ARCHITECTURES "arm64")
else()
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64")
endif()
set(CMAKE_CXX_VISIBILITY_PRESET hidden)

project(uvBot VERSION 1.0.0)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.cc)
if (ANDROID OR IOS)
    # recorder.cc spawns ffmpeg.exe as a subprocess via ext/subprocess.hpp,
    # which pulls in Windows.h unconditionally - desktop-only, no equivalent
    # on mobile, and the Recorder UI tab in gui.cc is already gated out there.
    list(FILTER SOURCES EXCLUDE REGEX ".*recorder\\.cc$")
endif()
add_library(${PROJECT_NAME} SHARED ${SOURCES})

if (NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "Unable to find Geode SDK! Please define GEODE_SDK environment variable to point to Geode")
else()
    message(STATUS "Found Geode: $ENV{GEODE_SDK}")
endif()

add_subdirectory($ENV{GEODE_SDK} ${CMAKE_CURRENT_BINARY_DIR}/geode)

CPMAddPackage("gh:matcool/gd-imgui-cocos#geode")
# CPMAddPackage("gh:maxnut/GDReplayFormat#72078e5")

target_include_directories(${PROJECT_NAME} PRIVATE ext/)
target_link_libraries(${PROJECT_NAME} imgui-cocos)

setup_geode_mod(${PROJECT_NAME})
