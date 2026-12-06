
cmake_minimum_required(VERSION 3.24)

project(chess_engine LANGUAGES CXX)

# C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Default build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Compiler warnings
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra)
endif()

# Engine library
file(GLOB ENGINE_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_SOURCE_DIR}/src/*.cpp
)

list(FILTER ENGINE_SOURCES EXCLUDE REGEX ".*/main\\.cpp$")

add_library(engine_lib STATIC ${ENGINE_SOURCES})

target_include_directories(engine_lib PUBLIC
    ${CMAKE_SOURCE_DIR}/include
)

# Engine executable
add_executable(chess_engine src/main.cpp)

target_link_libraries(chess_engine PRIVATE engine_lib)

# GoogleTest
include(FetchContent)

FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(googletest)

# Testing
enable_testing()

file(GLOB TEST_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_SOURCE_DIR}/tests/*.cpp
)

add_executable(chess_tests ${TEST_SOURCES})

target_link_libraries(chess_tests PRIVATE
    engine_lib
    GTest::gtest_main
)

include(GoogleTest)

gtest_discover_tests(chess_tests)
