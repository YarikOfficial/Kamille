#pragma once

#include "position.h"
#include "make_move.h"
#include "zobrist.h"

typedef enum SCORE_TYPE : uint8_t {
    SCORE_LOWER,
    SCORE_EXACT,
    SCORE_UPPER
} score_type_t;

typedef struct tt_entry_s {
    uint64_t hash;
    uint32_t half_moves;
    uint32_t depth;
    move_t best_move;
    int score;
    score_type_t score_type;
} tt_entry_t;

int negamax(position_t *pos, uint32_t depth, int alpha, int beta, move_t *return_best);

tt_entry_t tt_read(zhash_t hash);
bool is_entry_valid(tt_entry_t *entry, position_t *pos, uint32_t depth, int alpha, int beta);