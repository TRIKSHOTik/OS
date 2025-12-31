cmake_minimum_required(VERSION 3.10)
project(TestProject)

set(LIBRARY_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../library")

add_library(Number STATIC IMPORTED)
set_target_properties(Number PROPERTIES
        IMPORTED_LOCATION "${LIBRARY_DIR}/build/lib/Number.a"
)

add_library(Vector SHARED IMPORTED)

set_target_properties(Vector PROPERTIES
        IMPORTED_LOCATION "${LIBRARY_DIR}/build/lib/Vector.so"
)

include_directories("${LIBRARY_DIR}/include")

add_executable(test main.cpp)
target_link_libraries(test Number Vector)
