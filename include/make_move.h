#pragma once

#include <stdint.h>

#include "position.h"

#define WHITE_KS_KING_CASTLE (square_t){.rank = 0, .file = 6}
#define WHITE_QS_KING_CASTLE (square_t){.rank = 0, .file = 2}
#define BLACK_KS_KING_CASTLE (square_t){.rank = 7, .file = 6}
#define BLACK_QS_KING_CASTLE (square_t){.rank = 7, .file = 2}

#define WHITE_KS_ROOK_CASTLE (square_t){.rank = 0, .file = 5}
#define WHITE_QS_ROOK_CASTLE (square_t){.rank = 0, .file = 3}
#define BLACK_KS_ROOK_CASTLE (square_t){.rank = 7, .file = 5}
#define BLACK_QS_ROOK_CASTLE (square_t){.rank = 7, .file = 3}

#define WHITE_KS_ROOK (square_t){.rank = 0, .file = 7}
#define WHITE_QS_ROOK (square_t){.rank = 0, .file = 0}
#define BLACK_KS_ROOK (square_t){.rank = 7, .file = 7}
#define BLACK_QS_ROOK (square_t){.rank = 7, .file = 0}

#define WHITE_PROMOTION_RANK 7
#define BLACK_PROMOTION_RANK 0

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

void unmake_move(position_t *pos, move_t *move);