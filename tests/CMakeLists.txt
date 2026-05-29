cmake_minimum_required(VERSION 3.14)

project(RCSP
    VERSION 1.0
    DESCRIPTION "Algorithm implementation for the Resource-Constrained Shortest Path problem"
    LANGUAGES CXX
)

set(appName rcsp_solver_tests)

# =========================
# Compiler settings
# =========================
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if (MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# =========================
# Include directories
# =========================
include_directories(${PROJECT_SOURCE_DIR}/../include)

# =========================
# Source files
# =========================
set(SOURCES
    heuristic_tests.cpp
    bucket_queue_tests.cpp
    solver_tests.cpp
    run_tests.cpp
    ../src/graph.cpp
    ../src/utils.cpp
    ../src/graph_importer.cpp
    ../src/priority_queue.cpp
    ../src/heuristic.cpp
    ../src/irca_solver.cpp
    ../src/label.cpp
    ../src/nwrca_solver.cpp
    ../src/label_collection.cpp
)

# =========================
# Executable
# =========================
add_executable(${appName} ${SOURCES})

# =========================
# Optional: optimization flags
# =========================
option(ENABLE_OPTIMIZATION "Enable compiler optimizations" ON)

if (ENABLE_OPTIMIZATION)
    if (MSVC)
        target_compile_options(${appName} PRIVATE /O2)
    else()
        target_compile_options(${appName} PRIVATE -O3)
    endif()
endif()

# =========================
# Optional: debug flags
# =========================
option(ENABLE_DEBUG "Enable debug symbols" OFF)

if (ENABLE_DEBUG)
    target_compile_options(${appName} PRIVATE -g)
endif()

