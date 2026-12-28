cmake_minimum_required(VERSION 3.16)

project(LaserChess VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find SFML 3
find_package(SFML 3 REQUIRED COMPONENTS Graphics Window System)

# Source files (new .cpp files in src/ are picked up automatically)
file(GLOB SOURCES CONFIGURE_DEPENDS "src/*.cpp")

# Compile executable
add_executable(app ${SOURCES})

target_compile_options(app PRIVATE -Wall -Wextra)

# Lets the game find its images no matter where it is started from
target_compile_definitions(app PRIVATE ASSET_DIR="${CMAKE_SOURCE_DIR}/assets")

# Link executable to SFML 3
target_link_libraries(app PRIVATE
    SFML::Graphics
    SFML::Window
    SFML::System
)
