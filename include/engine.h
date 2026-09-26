#pragma once

#include "position.h"

#include <stdio.h>
#include <stdint.h>

#define ENGINE_DEFAULT_DEPTH 4

enum ENGINE_STATUS { 
    ENGINE_INACTIVE, 
    ENGINE_WAITING,

    ENGINE_SEARCHING, 
};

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