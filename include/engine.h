#pragma once

#include "position.h"
#include "make_move.h"

#include <stdio.h>
#include <stdint.h>
#include <threads.h>

#define ENGINE_DEFAULT_DEPTH 6

#define TT_SIZE (1 << 20)
#define TT_MASK (TT_SIZE - 1)

typedef enum ENGINE_STATUS : uint8_t { 
    ENGINE_INACTIVE, 
    ENGINE_WAITING,
    ENGINE_SEARCHING, 
} engine_status_t;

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

typedef struct engine_s {
    thrd_t thread;
    pthread_mutex_t mtx;

    _Atomic engine_status_t status;
    _Atomic bool stopping;

    uint32_t depth;

    position_t pos;
} engine_t;

void tt_reset();

void engine_start();
void engine_go();
void engine_stop();

bool engine_is_ready();
position_t* engine_get_position();

static inline void engine_error(const char *msg) {
    fprintf(stderr, "Engine error: %s\n", msg);
}