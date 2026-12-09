cmake_minimum_required(VERSION 3.22.1)
project(nativeframeproc LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

get_filename_component(
    NATIVE_CORE_DIR
    "${CMAKE_CURRENT_LIST_DIR}/../../../../../native-core"
    ABSOLUTE
)

add_subdirectory("${NATIVE_CORE_DIR}" frameproc_build)

add_library(nativeframeproc SHARED
    jni_bridge.cpp
)

find_library(log-lib log)
find_library(jnigraphics-lib jnigraphics)

target_link_libraries(nativeframeproc PRIVATE
    frameproc
    ${log-lib}
    ${jnigraphics-lib}
)
