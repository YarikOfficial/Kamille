#pragma once

#include <stdint.h>
#include <assert.h>
#include <stdlib.h>

#include "chess_types.h"

#define MAGIC_SEED 0xAABBCCDDEEFF0011ULL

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

static const bb_t BB_PATH_WHITE_OO  = UINT64_C(0x0000000000000060); // f1, g1
static const bb_t BB_PATH_BLACK_OO  = UINT64_C(0x6000000000000000); // f8, g8
static const bb_t BB_PATH_WHITE_OOO = UINT64_C(0x000000000000000E); // b1, c1, d1
static const bb_t BB_PATH_BLACK_OOO = UINT64_C(0x0E00000000000000); // b8, c8, d8

static const bb_t BB_BLACK_SQUARES = UINT64_C(0x5555555555555555);
static const bb_t BB_WHITE_SQUARES = UINT64_C(0xAAAAAAAAAAAAAAAA);

typedef struct magics_s {
    bb_t *moves;
    uint64_t magic;
    uint64_t mask;
    size_t shift;
} magic_t;

void bb_on_empty_attacks_init();

void magic_init();

void bb_print(bb_t bb);

static inline uint32_t magic_index(const magic_t *magic, bb_t occ) {
    occ &= magic->mask;
    occ *= magic->magic;
    occ >>= magic->shift;
    return occ;
}

static inline bb_t bb_attacks_pawn(square_t sq, color_t col) {
    assert(is_square_valid(sq));
    extern bb_t raw_attacks_pawn[COLOR_NB][SQUARE_NB];

    return raw_attacks_pawn[col][sq];
}

static inline bb_t bb_attacks_knight(square_t sq) {
    assert(is_square_valid(sq));
    extern bb_t raw_attacks_pieces[PIECETYPE_NB][SQUARE_NB];

    return raw_attacks_pieces[KNIGHT][sq];
}

static inline bb_t bb_attacks_bishop(square_t sq, bb_t occ) {
    assert(is_square_valid(sq));
    extern magic_t bishop_magics[SQUARE_NB];
    const magic_t *magic = &bishop_magics[sq];

    return magic->moves[magic_index(magic, occ)];
}

static inline bb_t bb_attacks_rook(square_t sq, bb_t occ) {
    assert(is_square_valid(sq));
    extern magic_t rook_magics[SQUARE_NB];
    const magic_t *magic = &rook_magics[sq];

    return magic->moves[magic_index(magic, occ)];
}

static inline bb_t bb_attacks_queen(square_t sq, bb_t occ) {
    assert(is_square_valid(sq));
    return bb_attacks_bishop(sq, occ) | bb_attacks_rook(sq, occ);
}

static inline bb_t bb_attacks_king(square_t sq) {
    assert(is_square_valid(sq));
    extern bb_t raw_attacks_pieces[PIECETYPE_NB][SQUARE_NB];

    return raw_attacks_pieces[KING][sq];
}

static inline bb_t bb_attacks(piecetype_t piecetype, square_t sq, bb_t occ) {
    assert(is_square_valid(sq));
    assert(piecetype >= KNIGHT && piecetype <= KING);
    switch (piecetype) {
        case KNIGHT: return bb_attacks_knight(sq);
        case BISHOP: return bb_attacks_bishop(sq, occ);
        case ROOK: return bb_attacks_rook(sq, occ);
        case QUEEN: return bb_attacks_queen(sq, occ);
        case KING: return bb_attacks_king(sq);
        default: return 0;
    }
}

static inline bb_t shift_n(bb_t bb)  {return (bb << 8);}
static inline bb_t shift_e(bb_t bb)  {return (bb << 1) & ~BB_FILE_A;}
static inline bb_t shift_ne(bb_t bb) {return (bb << 9) & ~BB_FILE_A;}
static inline bb_t shift_nw(bb_t bb) {return (bb << 7) & ~BB_FILE_H;}

static inline bb_t shift_s(bb_t bb)  {return (bb >> 8);}
static inline bb_t shift_w(bb_t bb)  {return (bb >> 1) & ~BB_FILE_H;}
static inline bb_t shift_sw(bb_t bb) {return (bb >> 9) & ~BB_FILE_H;}
static inline bb_t shift_se(bb_t bb) {return (bb >> 7) & ~BB_FILE_A;}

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
    return __builtin_popcountll(x);
}

static inline bb_t bb_square(square_t sq) {
    assert(is_square_valid(sq));
    return (bb_t)1 << sq;
}

static inline bb_t bb_rank(uint8_t rank) {
    assert(is_rank_valid(rank));
    return BB_RANK_1 << (FILE_NB * rank);
}

static inline bb_t bb_square_rank(square_t sq) {
    assert(is_square_valid(sq));
    return bb_rank(get_rank(sq));
}

static inline bb_t bb_file(uint8_t file) {
    assert(is_file_valid(file));
    return BB_FILE_A << file;
}

static inline bb_t bb_square_file(square_t sq) {
    assert(is_square_valid(sq));
    return bb_file(get_file(sq));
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