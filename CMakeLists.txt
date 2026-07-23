cmake_minimum_required(VERSION 3.10)
project(spinning_fish)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenCV REQUIRED)

# PocketSphinx 5.x, built locally under pocketsphinx/install. It ships only a
# pkg-config file (no CMake package config), so we locate it via pkg-config.
set(POCKETSPHINX_PREFIX "${CMAKE_CURRENT_SOURCE_DIR}/pocketsphinx/install"
    CACHE PATH "PocketSphinx install prefix")
find_package(PkgConfig REQUIRED)
set(ENV{PKG_CONFIG_PATH} "${POCKETSPHINX_PREFIX}/lib/pkgconfig:$ENV{PKG_CONFIG_PATH}")
pkg_check_modules(POCKETSPHINX REQUIRED IMPORTED_TARGET pocketsphinx)

# Microphone capture via PulseAudio's simple API.
pkg_check_modules(PULSE REQUIRED IMPORTED_TARGET libpulse-simple)

find_package(Threads REQUIRED)

# Each module is a separately-compiled translation unit with its declarations
# in a matching .h. This is robust to adding more files later.
add_executable(spinning_fish
    main.cpp
    camera/camera.cpp
    audio/audio.cpp
    servo/servo.cpp
    serial/serial.cpp)

# Include dirs so the "camera.h"/"audio.h"/"servo.h"/"serial.h" includes resolve.
target_include_directories(spinning_fish PRIVATE
    ${OpenCV_INCLUDE_DIRS}
    ${CMAKE_CURRENT_SOURCE_DIR}/camera
    ${CMAKE_CURRENT_SOURCE_DIR}/audio
    ${CMAKE_CURRENT_SOURCE_DIR}/servo
    ${CMAKE_CURRENT_SOURCE_DIR}/serial)

target_link_libraries(spinning_fish PRIVATE
    ${OpenCV_LIBS}
    PkgConfig::POCKETSPHINX
    PkgConfig::PULSE
    Threads::Threads)

# Embed an rpath so the executable finds libpocketsphinx.so.5 in the local
# prefix at runtime without needing LD_LIBRARY_PATH.
set_target_properties(spinning_fish PROPERTIES
    BUILD_RPATH "${POCKETSPHINX_PREFIX}/lib")
