cmake_minimum_required(VERSION 3.20)
project(Kamille LANGUAGES C)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# add_compile_options(-Wall -Wextra -Wpedantic -Werror)

add_executable(Kamille 
    src/main.c
    src/engine.c
    src/evaluate.c
    src/make_move.c
    src/move_generator.c
    src/position.c
    src/uci.c
    src/zobrist.c
    src/fen.c
    src/search.c
    src/bitboard.c
    src/splitmix.c
)
target_include_directories(Kamille PUBLIC include)
target_link_libraries(Kamille m)

add_executable(KamilleTest
    test/main.c
    src/engine.c
    src/evaluate.c
    src/make_move.c
    src/move_generator.c
    src/position.c
    src/uci.c
    src/zobrist.c
    src/fen.c
    src/search.c
    src/profile.c
    src/bitboard.c
    src/splitmix.c
)
target_include_directories(KamilleTest PUBLIC include)
target_link_libraries(KamilleTest m)
target_compile_definitions(KamilleTest PRIVATE ENGINE_PROFILE)