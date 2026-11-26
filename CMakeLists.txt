cmake_minimum_required(VERSION 3.20)
project(Kamille LANGUAGES C)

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
)

target_include_directories(Kamille
    PUBLIC
        include
)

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
)

target_compile_definitions(KamilleTest PRIVATE ENGINE_PROFILE)

target_include_directories(KamilleTest
    PUBLIC
        include
)