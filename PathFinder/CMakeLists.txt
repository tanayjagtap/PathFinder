cmake_minimum_required(VERSION 3.22)

project(PathFinder
    VERSION 0.1.0
    DESCRIPTION "Intelligent Pathfinding and Algorithm Visualization Engine"
    LANGUAGES CXX
)

# Enforce C++17 across all targets
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Put compiled binaries in build/bin for predictable execution
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

# Prefer system-installed SFML 3 (e.g., via MSYS2 UCRT64); otherwise fetch SFML 3.0.0 automatically
find_package(SFML 3 COMPONENTS Graphics Window System QUIET)

if(NOT SFML_FOUND)
    message(STATUS "System SFML 3 not found. Fetching SFML 3.0.0 via CMake FetchContent...")
    include(FetchContent)
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "Build static SFML libraries" FORCE)
    set(SFML_BUILD_AUDIO OFF CACHE BOOL "Disable SFML Audio module" FORCE)
    set(SFML_BUILD_NETWORK OFF CACHE BOOL "Disable SFML Network module" FORCE)

    FetchContent_Declare(
        SFML
        GIT_REPOSITORY https://github.com/SFML/SFML.git
        GIT_TAG        3.0.0
        GIT_SHALLOW    ON
    )
    FetchContent_MakeAvailable(SFML)
endif()

# Shared core library used by both the desktop app and unit tests
add_library(PathFinderCore
    src/Node.cpp
    src/Grid.cpp
    src/BFS.cpp
    src/DFS.cpp
    src/Dijkstra.cpp
    src/AStar.cpp
    src/Statistics.cpp
)

target_include_directories(PathFinderCore
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_link_libraries(PathFinderCore
    PUBLIC
        SFML::Graphics
        SFML::Window
        SFML::System
)

add_executable(PathFinder
    src/main.cpp
    src/Visualizer.cpp
)

target_link_libraries(PathFinder
    PRIVATE
        PathFinderCore
)

# Enable helpful compiler warnings without breaking third-party headers
if(MSVC)
    target_compile_options(PathFinderCore PRIVATE /W4)
    target_compile_options(PathFinder PRIVATE /W4)
else()
    target_compile_options(PathFinderCore PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(PathFinder PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Unit tests
enable_testing()

add_executable(PathFinderTests
    tests/test_phase3.cpp
)

add_executable(PathFinderPhase4Tests
    tests/test_phase4.cpp
)

add_executable(PathFinderPhase6Tests
    tests/test_phase6.cpp
)

add_executable(PathFinderPhase7Tests
    tests/test_phase7.cpp
)

target_link_libraries(PathFinderTests
    PRIVATE
        PathFinderCore
)

target_link_libraries(PathFinderPhase4Tests
    PRIVATE
        PathFinderCore
)

target_link_libraries(PathFinderPhase6Tests
    PRIVATE
        PathFinderCore
)

target_link_libraries(PathFinderPhase7Tests
    PRIVATE
        PathFinderCore
)

add_test(NAME Phase3Tests COMMAND PathFinderTests)
add_test(NAME Phase4Tests COMMAND PathFinderPhase4Tests)
add_test(NAME Phase6Tests COMMAND PathFinderPhase6Tests)
add_test(NAME Phase7Tests COMMAND PathFinderPhase7Tests)
