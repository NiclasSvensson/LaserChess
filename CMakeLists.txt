cmake_minimum_required(VERSION 3.16)

project(LaserChess VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Debug or Release" FORCE)
endif()

# Which version to build: cmake -S . -B build -DGAME=2D (or 3D)
set(GAME "2D" CACHE STRING "Version of the game to build: 2D or 3D")
set_property(CACHE GAME PROPERTY STRINGS 2D 3D)

# Source files (new .cpp files are picked up automatically). The rules in
# src/core and the computer player in src/ai are shared by both versions.
if(GAME STREQUAL "2D")
    file(GLOB SOURCES CONFIGURE_DEPENDS "src/core/*.cpp" "src/ai/*.cpp" "src/2d/*.cpp")
    set(SOURCE_DIR src/2d)

    find_package(SFML 3 REQUIRED COMPONENTS Graphics Window System)
    set(LIBRARIES SFML::Graphics SFML::Window SFML::System)
elseif(GAME STREQUAL "3D")
    file(GLOB SOURCES CONFIGURE_DEPENDS "src/core/*.cpp" "src/ai/*.cpp" "src/3d/*.cpp")
    set(SOURCE_DIR src/3d)

    # raylib is downloaded and built the first time
    include(FetchContent)
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(raylib
        URL https://github.com/raysan5/raylib/archive/refs/tags/5.5.tar.gz
        DOWNLOAD_EXTRACT_TIMESTAMP ON
    )
    FetchContent_MakeAvailable(raylib)
    set(LIBRARIES raylib)
else()
    message(FATAL_ERROR "GAME has to be 2D or 3D, not \"${GAME}\"")
endif()

message(STATUS "Building the ${GAME} version")

# Compile executable
add_executable(app ${SOURCES})
target_include_directories(app PRIVATE src/core src/ai ${SOURCE_DIR})
target_compile_options(app PRIVATE -Wall -Wextra)

# The computer player thinks in its own thread
find_package(Threads REQUIRED)

# Lets the game find its images and models no matter where it is started from
target_compile_definitions(app PRIVATE ASSET_DIR="${CMAKE_SOURCE_DIR}/assets")

target_link_libraries(app PRIVATE ${LIBRARIES} Threads::Threads)

# No compiler warnings about raylib's own files
if(GAME STREQUAL "3D")
    target_include_directories(app SYSTEM PRIVATE ${raylib_SOURCE_DIR}/src)
endif()
