#pragma once

#include "make_move.h"
#include "position.h"

#define MOVE_BUFFER_LIMIT 256

typedef struct move_vector_s {
    move_t *array;
    int size;
    int cap;
} move_vector_t;

int get_pawn_moves(position_t* pos, square_t square, piece_t piece, square_t* return_targets);
int get_knight_moves(position_t* pos, square_t square, piece_t piece, square_t* return_targets);
int get_bishop_moves(position_t* pos, square_t square, piece_t piece, square_t* return_targets);
int get_rook_moves(position_t* pos, square_t square, piece_t piece, square_t* return_targets);
int get_queen_moves(position_t* pos, square_t square, piece_t piece, square_t* return_targets);
int get_king_moves(position_t* pos, square_t square, piece_t piece, square_t* return_targets);

bool is_move_legal(position_t *pos, move_t *move);
move_t generate_move(position_t *pos, square_t from, square_t to, 
                     piece_t piece, piece_t capture, piece_t promote_to);
int generate_moves(position_t *pos, move_t *moves);
int generate_volatile(position_t *pos, move_t *moves);

void print_move(move_t *move, const char* msg);
void print_square(square_t square);
void print_move_verbose(position_t *pos, move_t *move, const char* msg);

static inline bool is_king_in_check(position_t *pos, color_t side) {
    return is_square_attacked(pos, find_king(pos, side), opposite(side));
}