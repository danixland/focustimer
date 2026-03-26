cmake_minimum_required(VERSION 3.20)
project(focustimer VERSION 0.1.0 LANGUAGES CXX)

# Default to a user-local install prefix so `cmake --install` works without sudo.
# Override with: cmake -DCMAKE_INSTALL_PREFIX=/usr ...
if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set(CMAKE_INSTALL_PREFIX "$ENV{HOME}/.local"
        CACHE PATH "Install path prefix (default: ~/.local)" FORCE)
endif()

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.4 REQUIRED COMPONENTS Core Widgets Multimedia DBus)

# Per-target warning flags are set on each target below.

# ── Main application ──────────────────────────────────────────────────────────
add_executable(focustimer
    src/main.cpp
    src/MainWindow.cpp
    src/NotificationManager.cpp
    src/OverlayWindow.cpp
    src/SoundManager.cpp
    src/TimerEngine.cpp
    src/TrayIcon.cpp
)
target_compile_features(focustimer PRIVATE cxx_std_23)
target_compile_options(focustimer PRIVATE -Wall -Wextra -Wpedantic)
target_include_directories(focustimer PRIVATE src)
target_link_libraries(focustimer PRIVATE Qt6::Core Qt6::Widgets Qt6::Multimedia Qt6::DBus)
# Compile-time assets path: build-tree runs find assets in the source tree;
# installed runs find them under $PREFIX/share/focustimer.
target_compile_definitions(focustimer PRIVATE
    ASSETS_DIR="${CMAKE_SOURCE_DIR}/assets"
)

# ── TimerEngine test harness ──────────────────────────────────────────────────
add_executable(test_engine
    tests/test_engine.cpp
    src/TimerEngine.cpp
)
target_compile_features(test_engine PRIVATE cxx_std_23)
target_compile_options(test_engine PRIVATE -Wall -Wextra -Wpedantic)
target_include_directories(test_engine PRIVATE src)
target_link_libraries(test_engine PRIVATE Qt6::Core)

# ── Install ───────────────────────────────────────────────────────────────────
include(GNUInstallDirs)
install(TARGETS focustimer DESTINATION "${CMAKE_INSTALL_BINDIR}")
# .desktop file will be installed once it exists:
# install(FILES focustimer.desktop DESTINATION "${CMAKE_INSTALL_DATADIR}/applications")
# Installed assets:
install(DIRECTORY assets/sounds/
    DESTINATION "${CMAKE_INSTALL_DATADIR}/focustimer/sounds"
    FILES_MATCHING PATTERN "*.ogg" PATTERN "*.wav"
)
