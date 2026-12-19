#pragma once

#include <stdint.h>
#include <assert.h>
#include <stdlib.h>

#include "chess_types.h"

typedef uint64_t bb_t;

void bitboard_init();
bb_t attacks(piece_t piece, square_t sq);

void bb_print(bb_t bb);

static inline square_t bb_first(bb_t bb) {
    assert(bb != 0);
    return __builtin_ctzll(bb);
}

static inline square_t bb_pop(bb_t *bb) {
    square_t sq = bb_first(*bb);
    *bb &= *bb - 1;
    return sq;
}

static inline size_t bb_popcount(bb_t x) {
    size_t count = 0;
    while (x) {
        count++;
        x &= x - 1;
    }
    return count;
}

static inline bb_t bb_square(square_t sq) {
    assert(is_square_valid(sq));
    return (bb_t)1 << sq;
}

static inline void bb_set(bb_t *bb, square_t sq) {
    assert(is_square_valid(sq));
    *bb |= bb_square(sq);
}

static inline void bb_reset(bb_t *bb, square_t sq) {
    assert(is_square_valid(sq));
    *bb &= ~bb_square(sq);
}

static inline bool bb_is_set(bb_t bb, square_t sq) {
    assert(is_square_valid(sq));
    return bb & bb_square(sq);
}