cmake_minimum_required(VERSION 3.20)
project(Kamille LANGUAGES C)

#add_compile_options(-Wall -Wextra -Wpedantic -Werror)

add_executable(Kamille 
    src/main.c
    src/engine.c
    src/evaluate.c
    src/make_move.c
    src/move_generator.c
    src/position.c
    src/uci.c
    src/zobrist.c
)

target_include_directories(Kamille
    PUBLIC
        include
)