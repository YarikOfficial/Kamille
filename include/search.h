#pragma once

#include "position.h"
#include "make_move.h"
#include "zobrist.h"

#define PRIORITY_TT_BEST    100000
#define PRIORITY_PROMOTE_Q  5000
#define PRIORITY_CAPTURE    3000 // +- MVV-LVA
#define PRIORITY_KILLER     3000
#define PRIORITY_PROMOTE_N  1500
#define PRIORITY_SEE        2000

typedef enum SCORE_TYPE : uint8_t {
    SCORE_LOWER,
    SCORE_EXACT,
    SCORE_UPPER
} score_type_t;

typedef struct tt_entry_s {
    uint64_t hash;
    uint32_t ply;
    uint32_t depth;
    move_t best_move;
    int score;
    score_type_t score_type;
} tt_entry_t;

int negamax(position_t *pos, uint32_t depth, int alpha, int beta, move_t *return_best);

tt_entry_t tt_read(zhash_t hash);
bool is_entry_valid(tt_entry_t *entry, position_t *pos, uint32_t depth, int alpha, int beta);