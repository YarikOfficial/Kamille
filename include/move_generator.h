#pragma once

#include "make_move.h"
#include "position.h"

#define MOVE_VEC_CAP 2
#define DIRECTIONS_COUNT 8
#define KNIGHT_OFFSETS_COUNT 8
#define DIRECTIONS_SEP 4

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

move_t generate_move(position_t *pos, square_t from, square_t to, 
                     piece_t piece, piece_t capture, piece_t promote_to);
move_vector_t* generate_moves(position_t *pos);

void move_vector_free(move_vector_t *mv);

void print_move(move_t *move, const char* msg);
void print_square(square_t square);
void print_move_verbose(position_t *pos, move_t *move, const char* msg);