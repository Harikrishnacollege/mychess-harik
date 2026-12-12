cmake_minimum_required(VERSION 3.20)

project(chesslab_engine VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(CHESSLAB_BUILD_TESTS "Build ChessLab engine tests" ON)
option(CHESSLAB_USE_SYSTEM_GTEST "Use a pre-installed GoogleTest package" OFF)

add_library(chess_engine STATIC
    src/board/board.cpp
    src/evaluation/evaluation.cpp
    src/evaluation/king_safety.cpp
    src/evaluation/mobility.cpp
    src/evaluation/pawn_structure.cpp
    src/evaluation/piece_square_tables.cpp
    src/evaluation/positional_bonuses.cpp
    src/movegen/attacks.cpp
    src/movegen/legal.cpp
    src/movegen/movegen.cpp
    src/perft/perft.cpp
    src/search/search.cpp
    src/utils/square.cpp
)

target_include_directories(chess_engine
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(chess_engine PUBLIC cxx_std_20)

if(MSVC)
    target_compile_options(chess_engine PRIVATE /W4 /permissive-)
else()
    target_compile_options(chess_engine PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(chess_engine_cli src/main.cpp)
target_link_libraries(chess_engine_cli PRIVATE chess_engine)

if(CHESSLAB_BUILD_TESTS)
    include(CTest)
    enable_testing()

    if(CHESSLAB_USE_SYSTEM_GTEST)
        find_package(GTest CONFIG REQUIRED)
    else()
        include(FetchContent)
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
        FetchContent_Declare(
            googletest
            URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
            DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        )
        FetchContent_MakeAvailable(googletest)
    endif()

    add_executable(chess_engine_tests
        tests/board_tests.cpp
        tests/evaluation_tests.cpp
        tests/legal_tests.cpp
        tests/movegen_tests.cpp
        tests/perft_tests.cpp
        tests/search_tests.cpp
    )
    target_link_libraries(chess_engine_tests PRIVATE chess_engine GTest::gtest_main)

    include(GoogleTest)
    gtest_discover_tests(chess_engine_tests)
endif()
