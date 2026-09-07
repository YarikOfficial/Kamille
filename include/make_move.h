#pragma once

#include "position.h"

#include <stdint.h>

typedef struct move_s {
    square_t from;
    square_t to;
    piece_t piece; // со знаком
    piece_t capture;
    piece_t promote_to : 6;
    bool castle : 1;
    bool en_passant : 1;
} move_t;

void make_move(position_t *pos, move_t *move);

void unmake_move(position_t *pos, position_flags_t old_flags, move_t* move);