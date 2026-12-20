#pragma once

#include <assert.h>
#include <stddef.h>
#include <stdint.h>

#define PROF_VAR_MAX 255
#define PROF_NAME_MAX 255
#define PROF_STACK_MAX 4096

typedef struct profile_frame_s {
  uint64_t start;
  uint64_t child_ticks;
  uint16_t idx;
} profile_frame_t;

typedef struct logs_s
{
  char     name[PROF_VAR_MAX][PROF_NAME_MAX];
  uint64_t total[PROF_VAR_MAX];
  uint64_t calls[PROF_VAR_MAX];
  profile_frame_t stack[PROF_STACK_MAX];
  size_t depth;
} logs_t;

extern logs_t logs;

// TEST TIME LOG
#ifdef ENGINE_PROFILE
#include <x86intrin.h>
#include <time.h>
#include <string.h>

static inline uint64_t get_ticks(void)
{
    _mm_lfence();
    uint64_t ticks = __rdtsc();
    _mm_lfence();
    return ticks;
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
    assert(idx < PROF_VAR_MAX);
    assert(logs.depth < PROF_STACK_MAX);
    if (idx >= PROF_VAR_MAX || logs.depth >= PROF_STACK_MAX) return;

    profile_frame_t *frame = &logs.stack[logs.depth++];
    frame->start = get_ticks();
    frame->child_ticks = 0;
    frame->idx = (uint16_t)idx;
    strncpy(logs.name[idx], name, PROF_NAME_MAX - 1);
    logs.name[idx][PROF_NAME_MAX - 1] = '\0';
    logs.calls[idx]++;
}

static inline void prof_time_end(size_t idx)
{
    assert(logs.depth > 0);
    if (logs.depth == 0) return;

    profile_frame_t *frame = &logs.stack[logs.depth - 1];
    assert(frame->idx == idx);
    if (frame->idx != idx) return;

    uint64_t elapsed = get_ticks() - frame->start;
    logs.total[idx] += elapsed - frame->child_ticks;
    logs.depth--;
    if (logs.depth > 0)
        logs.stack[logs.depth - 1].child_ticks += elapsed;
}

  #define PSTART(idx, name) prof_time_start(idx, name)
  #define PEND(idx)   prof_time_end(idx)
#else
  #define PSTART(idx, name) ((void)0)
  #define PEND(idx) ((void)0)
#endif
