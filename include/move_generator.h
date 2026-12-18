#pragma once

#include "position.h"

#include <stdio.h>
#include <ctype.h>

typedef struct move_s {
    square_t from;
    square_t to;
    piece_t piece;
    piece_t capture;
    piece_t promote_to;
    bool castle;
    bool en_passant;
} move_t;

enum {
    NORTH = 8,
    SOUTH = -8,
    EAST = 1,
    WEST = -1,
    NORTH_EAST = NORTH + EAST,
    NORTH_WEST = NORTH + WEST,
    SOUTH_EAST = SOUTH + EAST,
    SOUTH_WEST = SOUTH + WEST
};

// CORE
int generate_legal(position_t *pos, move_t *moves);
int generate_noisy(position_t *pos, move_t *moves);

// HELPERS
static inline bool is_capture(move_t *move) {
    return move->capture != PIECE_NONE || move->en_passant;
}

static inline bool match_move(move_t *a, move_t *b) {
    return a->piece == b->piece && a->capture == b->capture &&
           a->from == b->from && a->to == b->to &&
           a->promote_to == b->promote_to;
}


// PRINTING
static inline void print_square(square_t square) {
    printf("%c%d", get_file(square) + 'a', get_rank(square) + 1);
}

static inline void print_move(move_t *move, const char* msg) {
    printf("%s", msg);
    print_square(move->from);
    print_square(move->to);
    if (move->promote_to != PIECE_NONE) 
        printf("%c", tolower(piece_to_char(move->promote_to)));
}

static inline void println_move(move_t *move, const char* msg) {
    print_move(move, msg);
    putchar('\n');
    fflush(stdout);
}