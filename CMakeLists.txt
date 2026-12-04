cmake_minimum_required(VERSION 3.15)            # верси€
project(GravityAssistSim CXX)           # название

set(CMAKE_CXX_STANDARD 17)              # верси€ плюсов
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)     
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)            # отключение лишнего

add_subdirectory(libs/raylib)           # использование папки с библиотеками 

include_directories(include)            # путь к файлам дл€ их импортировани€ в main и тп

add_executable(GravityAssistSim src/main.cpp src/Simulation.cpp src/Renderer.cpp)       # что компилируетс€ вместе

target_link_libraries(GravityAssistSim PRIVATE raylib)          # использование библиотеки при компил€ции

target_compile_definitions(GravityAssistSim PRIVATE PROJECT_ROOT_DIR="${CMAKE_SOURCE_DIR}")     # путь дл€ создани€ папки output

