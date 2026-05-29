
cmake_minimum_required(VERSION 3.10)
project(RCSP_BaPCod)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 1. Include Directories (Where you put the .hpp files)
include_directories(${CMAKE_SOURCE_DIR}/include)

# 2. Library Path (Where you put librcsp.a)
link_directories(${CMAKE_SOURCE_DIR}/lib)

# 3. Define the executable
add_executable(RCSP_BaPCod main.cpp)

# 4. Link against the RCSP solver library
# Note: You may also need to link against pthreads or math libs depending on your OS
target_link_libraries(RCSP_BaPCod PRIVATE rcsp m pthread)

message(STATUS "Build project configured. Ensure librcsp.a is in /lib and headers in /include.")
