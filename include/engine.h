#pragma once

#include "position.h"
#include "make_move.h"

#include <stdio.h>
#include <stdint.h>

#define ENGINE_DEFAULT_DEPTH 5

#define TT_SIZE (1 << 20)
#define TT_MASK (TT_SIZE - 1)

enum ENGINE_STATUS { 
    ENGINE_INACTIVE, 
    ENGINE_WAITING,
    ENGINE_SEARCHING, 
};

typedef struct tt_entry_s {
    uint64_t hash;
    uint32_t depth;
    move_t best_move;
    int score;
} tt_entry_t;

typedef struct engine_s {
    pthread_t thread;
    pthread_mutex_t mtx;

    _Atomic enum ENGINE_STATUS status;
    _Atomic bool stopping;

    uint32_t depth;

    position_t pos;
} engine_t;

void engine_start();
void engine_go();
void engine_stop();

bool engine_is_ready();
position_t* engine_get_position();

static inline void engine_error(const char *msg) {
    fprintf(stderr, "Engine error: %s\n", msg);
}