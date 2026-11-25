#pragma once

#include "make_move.h"
#include "move_generator.h"

#include <stdio.h>
#include <stdint.h>
#include <threads.h>
#include <stdarg.h>

#define ENGINE_LOGS

#define ENGINE_DEFAULT_DEPTH 12
#define ENGINE_QUIESCENCE_DEPTH 16
#define ENGINE_CHECK_TIME_NODES 2048
#define ENGINE_TIME_SOFT_LIM 0.5f 
#define ENGINE_AW_WIDTH 20
#define ENGINE_AW_MISS_MULT 2
#define ENGINE_AW_DEPTH 5

#define PRIORITY_CAPTURE 1000
#define PRIORITY_TT_BEST 3000
#define PRIORITY_PROMOTE_Q 2000
#define PRIORITY_PROMOTE_N 500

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

    _Atomic engine_status_t status;
    _Atomic bool stopping;

    uint32_t depth;
    uint32_t cur_depth;
    uint64_t nodes;

    position_t pos;

    uint64_t wtime, winc;
    uint64_t btime, binc;
    uint64_t movestogo;

    uint64_t start_time;
    uint64_t time_budget;

    move_t pv[MOVE_BUFFER_LIMIT][MOVE_BUFFER_LIMIT];
    size_t pv_len[MOVE_BUFFER_LIMIT];
} engine_t;

void tt_reset();

void engine_start();
void engine_go(uint64_t wtime, uint64_t winc, uint64_t btime, uint64_t binc, uint64_t movestogo);
void engine_stop();

bool engine_is_ready();
position_t* engine_get_position();

void engine_set_depth(uint32_t depth);

static inline void engine_error(const char *msg) {
    fprintf(stderr, "Engine error: %s\n", msg);
}

static inline void engine_log(const char *format, ...) {
    #ifdef ENGINE_LOGS
    va_list va;
    va_start(va, format);
    vfprintf(stdout, format, va);
    fflush(stdout);
    va_end(va);
    #endif
}

static inline uint64_t get_time_ms()
{
    struct timespec tc;
    timespec_get(&tc, TIME_UTC);
    return (uint64_t)tc.tv_sec * 1000ULL + (uint64_t)tc.tv_nsec / 1000000ULL;
}