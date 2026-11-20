cmake_minimum_required(VERSION 3.15)
project(GravityAssistSim CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ????????? ?????? ????????? ?? ?????? ??????????? ??? CMake 4+
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)

add_subdirectory(libs/raylib)

include_directories(include)

add_executable(GravityAssistSim src/main.cpp src/Simulation.cpp src/Renderer.cpp)

target_link_libraries(GravityAssistSim PRIVATE raylib)

target_compile_definitions(GravityAssistSim PRIVATE PROJECT_ROOT_DIR="${CMAKE_SOURCE_DIR}")

