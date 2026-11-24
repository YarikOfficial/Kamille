#pragma once

#include "position.h"
#include "make_move.h"

#include <stdio.h>
#include <stdint.h>
#include <threads.h>
#include <stdarg.h>

#define ENGINE_DEFAULT_DEPTH 12
#define ENGINE_QUIESCENCE_DEPTH 16
#define ENGINE_CHECK_TIME_NODES 2048
#define ENGINE_TIME_SOFT_LIM 0.5f 

#define TT_SIZE (1 << 20)
#define TT_MASK (TT_SIZE - 1)

#define ENGINE_LOGS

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
    fprintf(stdout, "Engine log: ");
    vfprintf(stdout, format, va);
    fprintf(stdout, "\n");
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

struct log_vars
{
    uint64_t time_check, move_gen, mate_draw,
            quiescence, tt_lookup,
            reorder, make_unmake, write;
};

extern struct log_vars lv_tmp;
extern struct log_vars lv_total;

// TEST TIME LOG
#ifdef ENGINE_PROFILE
#include <x86intrin.h>

static inline uint64_t get_ticks(void)
{
    return __rdtsc();
}

static inline uint64_t ticks_to_ms()
{
    uint64_t ticks_start = get_ticks();
    struct timespec tc = {.tv_sec = 0, .tv_nsec = 1000000};
    nanosleep(&tc, NULL);
    uint64_t ticks_end = get_ticks();
    return ticks_end - ticks_start;
}

static inline void log_time_start(uint64_t *var)
{
    *var = get_ticks();
}

static inline void log_time_end(uint64_t *var, uint64_t *total)
{
    *var = get_ticks() - *var;
    *total += *var;
}

  #define PROF_START(t) log_time_start(&lv_tmp.t)
  #define PROF_END(t)   log_time_end(&lv_tmp.t, &lv_total.t)
#else
  #define PROF_START(t) ((void)0)
  #define PROF_END(t) ((void)0)
#endif
