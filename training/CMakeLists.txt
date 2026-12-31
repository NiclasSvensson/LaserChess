# Builds the Python module "laserchess" for the training. setup.sh runs this.
cmake_minimum_required(VERSION 3.16)

project(LaserChessTraining LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Python COMPONENTS Interpreter Development.Module REQUIRED)
execute_process(COMMAND ${Python_EXECUTABLE} -m pybind11 --cmakedir
                OUTPUT_VARIABLE pybind11_DIR OUTPUT_STRIP_TRAILING_WHITESPACE)
find_package(pybind11 CONFIG REQUIRED)
find_package(OpenMP REQUIRED)

set(ROOT ${CMAKE_SOURCE_DIR}/..)
add_library(core STATIC
    ${ROOT}/src/core/rules.cpp
    ${ROOT}/src/ai/position.cpp
    ${ROOT}/src/ai/planes.cpp
    ${ROOT}/src/ai/search.cpp
    ${ROOT}/src/ai/network.cpp
)
target_include_directories(core PUBLIC ${ROOT}/src/core ${ROOT}/src/ai)
target_compile_options(core PRIVATE -Wall -Wextra)
set_target_properties(core PROPERTIES POSITION_INDEPENDENT_CODE ON)

pybind11_add_module(laserchess bindings.cpp gamepool.cpp)
target_link_libraries(laserchess PRIVATE core OpenMP::OpenMP_CXX)
target_compile_options(laserchess PRIVATE -Wall -Wextra)

add_executable(test_rules test_rules.cpp)
target_link_libraries(test_rules PRIVATE core)
