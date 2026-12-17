#pragma once

#include <stdint.h>

#define PROF_VAR_MAX 255
#define PROF_NAME_MAX 255

typedef struct logs_s
{
  char     name[PROF_VAR_MAX][PROF_NAME_MAX];
  uint64_t tmp[PROF_VAR_MAX];
  uint64_t total[PROF_VAR_MAX];
} logs_t;

extern logs_t logs;

// TEST TIME LOG
#ifdef ENGINE_PROFILE
#include <x86intrin.h>
#include <time.h>
#include <string.h>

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

static inline void prof_time_start(size_t idx, const char *name)
{
    logs.tmp[idx] = get_ticks();
    strncpy(logs.name[idx], name, PROF_NAME_MAX);
}

static inline void prof_time_end(size_t idx)
{
    logs.tmp[idx] = get_ticks() - logs.tmp[idx];
    logs.total[idx] += logs.tmp[idx];
}

  #define PSTART(idx, name) prof_time_start(idx, name)
  #define PEND(idx)   prof_time_end(idx)
#else
  #define PSTART(idx, name) ((void)0)
  #define PEND(idx) ((void)0)
#endif