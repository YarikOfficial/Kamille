#pragma once

#include <stdint.h>

#include "position.h"

typedef struct move_s {
    square_t from;
    square_t to;
    piece_t piece; // со знаком
    piece_t capture;
    piece_t promote_to : 6;
    bool castle : 1;
    bool en_passant : 1;
} move_t;

#define MOVE_NONE (move_t){SQUARE_NONE, SQUARE_NONE, PIECE_NONE, PIECE_NONE, PIECE_NONE, false, false};

void make_move(position_t *pos, move_t *move);
void unmake_move(position_t *pos, flags_t old_flags, move_t *move);
void make_null_move(position_t *pos);
void unmake_null_move(position_t *pos, flags_t old_flags);


static inline bool is_move_capture(move_t *move) {
    return !match_piece(move->capture, PIECE_NONE);
}