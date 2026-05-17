cmake_minimum_required(VERSION 3.16)

project(FastRouteEngine VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

#set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -03")
add_compile_options(/W4 /O2)

include_directories(${PROJECT_SOURCE_DIR}/include)
include_directories(${PROJECT_SOURCE_DIR}/third_party)

file(GLOB_RECURSE SOURCES "src/*.cpp")

add_library(fastRouteEngine STATIC ${SOURCES})

add_executable(fastRouteEngine-preprocess
	src/main_preprocess.cpp
)
target_link_libraries(fastRouteEngine-preprocess fastRouteEngine)

# Executable: Query server
add_executable(fastRouteEngine-server
    src/main_server.cpp
)
target_link_libraries(fastRouteEngine-server fastRouteEngine)