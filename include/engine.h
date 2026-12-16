#pragma once

#include "position.h"
#include "search.h"

#include <stdio.h>
#include <stdint.h>
#include <threads.h>

#define ENGINE_AW_WIDTH 20
#define ENGINE_AW_MISS 100
#define ENGINE_AW_DEPTH 5

#define ENGINE_VER "v3 «Careless»"

typedef enum ENGINE_STATUS : uint8_t { 
    ENGINE_INACTIVE, 
    ENGINE_WAITING,
    ENGINE_SEARCHING, 
} engine_status_t;

typedef struct engine_s {
    // Engine Management
    thrd_t thread;
    _Atomic engine_status_t status;
    _Atomic bool stopping;

    // Position
    position_t pos;

    // Time management
    uint64_t wtime, winc;
    uint64_t btime, binc;
    uint64_t movestogo;
    uint64_t start_time;
    uint64_t movetime;

    // Search Management
    uint64_t nodes;
    uint16_t depth;

    // Lookup
    uint32_t lmrTable[SEARCH_DEPTH_MAX+1][MOVES_MAX];
} engine_t;

void tt_reset();

void engine_start();
void engine_go(uint64_t wtime, uint64_t winc, uint64_t btime, uint64_t binc, 
               uint64_t movestogo, uint64_t depth, uint64_t movetime);
void engine_stop();

bool engine_is_ready();
position_t* engine_get_position();

void engine_set_depth(uint32_t depth);

static inline void engine_error(const char *msg) {
    fprintf(stderr, "Engine error: %s\n", msg);
}