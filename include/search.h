#pragma once

#include <time.h>

#include "position.h"
#include "move_generator.h"
#include "zobrist.h"

#define SEARCH_DEPTH_MAX 128
#define SEARCH_QUIESCENCE_DEPTH_MAX 16

#define SEARCH_CHECK_TIME_NODES 2048
#define SEARCH_CHECK_LOW_LIMIT 100
#define SEARCH_TIME_SOFT_LIM 0.5f 

#define SEARCH_KILLER_LIMIT 3

#define LMR_NMOVE 2
#define LMR_DEPTH 3

#define PRIORITY_TT_BEST    100000
#define PRIORITY_PROMOTE_Q  5000
#define PRIORITY_CAPTURE    3000 // +- MVV-LVA
#define PRIORITY_KILLER     2000
#define PRIORITY_SEE_GOOD   0
#define PRIORITY_SEE_BAD   -5000
#define PRIORITY_PROMOTE_N  1500
#define PRIORITY_HISTORY    4
#define PRIORITY_ILLEGAL   -100000

#define TT_SIZE (1 << 22) // Баланс между размером и скоростью
#define TT_MASK (TT_SIZE - 1)

typedef enum SCORE_TYPE : uint8_t {
    SCORE_LOWER,
    SCORE_EXACT,
    SCORE_UPPER
} score_type_t;

typedef struct tt_entry_s {
    move_t best_move;
    uint64_t hash;
    int score;
    uint16_t halfmoves;
    uint16_t depth;
    uint16_t ply;
    score_type_t score_type;
} tt_entry_t;

typedef struct search_s {
    // Principle Variation
    move_t pv[SEARCH_DEPTH_MAX][SEARCH_DEPTH_MAX];
    size_t pv_len[SEARCH_DEPTH_MAX];

    // Killer moves
    move_t killers[SEARCH_DEPTH_MAX][SEARCH_KILLER_LIMIT];
    size_t killer_count[SEARCH_DEPTH_MAX];
    
    // History
    uint32_t history[COLOR_NB][RANKS * FILES][RANKS * FILES];

    // Time Budget
    uint64_t time_budget;

    // Tree
    uint64_t nodes;
    move_t best;
    uint16_t cur_depth;
} search_t;

int negamax(search_t *search, position_t *pos, int alpha, int beta, uint32_t depth, int ply);

tt_entry_t tt_read(zhash_t hash);
bool is_entry_valid(tt_entry_t *entry, position_t *pos, uint32_t depth, int alpha, int beta);

static inline uint64_t get_time_ms()
{
    struct timespec tc;
    timespec_get(&tc, TIME_UTC);
    return (uint64_t)tc.tv_sec * 1000ULL + (uint64_t)tc.tv_nsec / 1000000ULL;
}
