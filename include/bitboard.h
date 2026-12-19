#pragma once

#include <stdint.h>
#include <assert.h>
#include <stdlib.h>

#include "chess_types.h"

typedef uint64_t bb_t;

static const bb_t BB_FILE_A = UINT64_C(0x0101010101010101);
static const bb_t BB_FILE_B = UINT64_C(0x0202020202020202);
static const bb_t BB_FILE_C = UINT64_C(0x0404040404040404);
static const bb_t BB_FILE_D = UINT64_C(0x0808080808080808);
static const bb_t BB_FILE_E = UINT64_C(0x1010101010101010);
static const bb_t BB_FILE_F = UINT64_C(0x2020202020202020);
static const bb_t BB_FILE_G = UINT64_C(0x4040404040404040);
static const bb_t BB_FILE_H = UINT64_C(0x8080808080808080);

static const bb_t BB_RANK_1 = UINT64_C(0x00000000000000FF);
static const bb_t BB_RANK_2 = UINT64_C(0x000000000000FF00);
static const bb_t BB_RANK_3 = UINT64_C(0x0000000000FF0000);
static const bb_t BB_RANK_4 = UINT64_C(0x00000000FF000000);
static const bb_t BB_RANK_5 = UINT64_C(0x000000FF00000000);
static const bb_t BB_RANK_6 = UINT64_C(0x0000FF0000000000);
static const bb_t BB_RANK_7 = UINT64_C(0x00FF000000000000);
static const bb_t BB_RANK_8 = UINT64_C(0xFF00000000000000);

static const bb_t NOT_FILE_A = ~BB_FILE_A; 
static const bb_t NOT_FILE_H = ~BB_FILE_H;


enum {
    RANK_1,
    RANK_2,
    RANK_3,
    RANK_4,
    RANK_5,
    RANK_6,
    RANK_7,
    RANK_8,
};
enum {
    FILE_1,
    FILE_2,
    FILE_3,
    FILE_4,
    FILE_5,
    FILE_6,
    FILE_7,
    FILE_8,
};

void bitboard_init();
bb_t attacks(piece_t piece, square_t sq);

void bb_print(bb_t bb);

static inline bb_t shift_n(bb_t bb)  {return (bb << 8);}
static inline bb_t shift_e(bb_t bb)  {return (bb << 1) & NOT_FILE_A;}
static inline bb_t shift_ne(bb_t bb) {return (bb << 9) & NOT_FILE_A;}
static inline bb_t shift_nw(bb_t bb) {return (bb << 7) & NOT_FILE_H;}

static inline bb_t shift_s(bb_t bb)  {return (bb >> 8);}
static inline bb_t shift_w(bb_t bb)  {return (bb >> 1) & NOT_FILE_H;}
static inline bb_t shift_sw(bb_t bb) {return (bb >> 9) & NOT_FILE_H;}
static inline bb_t shift_se(bb_t bb) {return (bb >> 7) & NOT_FILE_A;}

static inline bb_t shift_dir(bb_t bb, direction_t dir) {
    switch (dir) {
        case NORTH:      return shift_n(bb);
        case SOUTH:      return shift_s(bb);
        case EAST:       return shift_e(bb);
        case WEST:       return shift_w(bb);
        case NORTH_EAST: return shift_ne(bb);
        case NORTH_WEST: return shift_nw(bb);
        case SOUTH_EAST: return shift_se(bb);
        case SOUTH_WEST: return shift_sw(bb);
        default:         return bb;
    }
}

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