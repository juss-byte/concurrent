cmake_minimum_required(VERSION 3.14)
project(clustering_project LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Threads REQUIRED)

add_executable(clustering_project
    src/main.cpp
    src/clustering.cpp
    src/benchmark.cpp
)

target_include_directories(clustering_project PRIVATE src)
target_link_libraries(clustering_project PRIVATE Threads::Threads)

# Release build by default for meaningful benchmarks
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()
