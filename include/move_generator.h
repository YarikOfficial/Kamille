#pragma once

#include "make_move.h"
#include "position.h"

#define MOVE_VEC_CAP 2

typedef struct move_vector_s {
    move_t *array;
    int size;
    int cap;
} move_vector_t;

int get_pawn_moves(position_t* pos, square_t* targets, square_t cur_square, piece_t piece);
int get_knight_moves(position_t* pos, square_t* targets, square_t cur_square, piece_t piece);
int get_bishop_moves(position_t* pos, square_t* targets, square_t cur_square, piece_t piece);
int get_rook_moves(position_t* pos, square_t* targets, square_t cur_square, piece_t piece);
int get_queen_moves(position_t* pos, square_t* targets, square_t cur_square, piece_t piece);
int get_king_moves(position_t* pos, square_t* targets, square_t cur_square, piece_t piece);
int get_moves(position_t* pos, square_t* targets, square_t cur_square, piece_t piece);

move_vector_t* generate_moves(position_t *pos);

void move_vector_free(move_vector_t *mv);