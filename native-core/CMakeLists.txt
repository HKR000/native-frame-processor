cmake_minimum_required(VERSION 3.16)
project(frameproc LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(frameproc STATIC
    src/frame_processor.cpp
)

target_include_directories(frameproc PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

if(NOT ANDROID)
    find_package(Threads REQUIRED)
    target_link_libraries(frameproc PUBLIC Threads::Threads)

    add_executable(frame_cli src/main_linux.cpp)
    target_link_libraries(frame_cli PRIVATE frameproc)
    target_compile_options(frame_cli PRIVATE -Wall -Wextra -g)
endif()
