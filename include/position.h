#pragma once

#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <assert.h>

#define FILES 8
#define RANKS 8

#define GAME_MAX 18000
#define MOVES_MAX 256

typedef enum : uint8_t {
    BLACK,
    WHITE,
    COLOR_NB,
    COLOR_NONE
} color_t;

typedef enum : uint8_t {
    BLACK_PAWN,
    BLACK_KNIGHT,
    BLACK_BISHOP,
    BLACK_ROOK,
    BLACK_QUEEN,
    BLACK_KING,
    WHITE_PAWN,
    WHITE_KNIGHT,
    WHITE_BISHOP,
    WHITE_ROOK,
    WHITE_QUEEN,
    WHITE_KING,
    PIECE_NB,
    PIECE_NONE
} piece_t;

typedef enum : uint8_t {
    PAWN,
    KNIGHT,
    BISHOP,
    ROOK,
    QUEEN,
    KING,
    PIECE_TYPE_NB,
} piece_type_t;

typedef uint8_t square_t;
typedef int8_t direction_t;
#define SQUARE_NONE ((square_t)(-1))

// Начальные позиции
#define POS_WHITE_QS_ROOK to_square(0, 0)
#define POS_WHITE_KS_ROOK to_square(0, 7)
#define POS_BLACK_QS_ROOK to_square(7, 0)
#define POS_BLACK_KS_ROOK to_square(7, 7)

// Позиции после рокировки
#define POS_WHITE_KS_CASTLE_KING to_square(0, 6)
#define POS_WHITE_QS_CASTLE_KING to_square(0, 2)
#define POS_BLACK_KS_CASTLE_KING to_square(7, 6)
#define POS_BLACK_QS_CASTLE_KING to_square(7, 2)

#define POS_WHITE_KS_CASTLE_ROOK to_square(0, 5)
#define POS_WHITE_QS_CASTLE_ROOK to_square(0, 3)
#define POS_BLACK_KS_CASTLE_ROOK to_square(7, 5)
#define POS_BLACK_QS_CASTLE_ROOK to_square(7, 3)

// Повышения
#define RANK_WHITE_PROMOTION 7
#define RANK_BLACK_PROMOTION 0

enum
{
    SQ_A1, SQ_B1, SQ_C1, SQ_D1, SQ_E1, SQ_F1, SQ_G1, SQ_H1,
    SQ_A2, SQ_B2, SQ_C2, SQ_D2, SQ_E2, SQ_F2, SQ_G2, SQ_H2,
    SQ_A3, SQ_B3, SQ_C3, SQ_D3, SQ_E3, SQ_F3, SQ_G3, SQ_H3,
    SQ_A4, SQ_B4, SQ_C4, SQ_D4, SQ_E4, SQ_F4, SQ_G4, SQ_H4,
    SQ_A5, SQ_B5, SQ_C5, SQ_D5, SQ_E5, SQ_F5, SQ_G5, SQ_H5,
    SQ_A6, SQ_B6, SQ_C6, SQ_D6, SQ_E6, SQ_F6, SQ_G6, SQ_H6,
    SQ_A7, SQ_B7, SQ_C7, SQ_D7, SQ_E7, SQ_F7, SQ_G7, SQ_H7,
    SQ_A8, SQ_B8, SQ_C8, SQ_D8, SQ_E8, SQ_F8, SQ_G8, SQ_H8,
    SQ_NONE,
    SQUARE_NB = 64
};

enum {
    NORTH = 8,
    SOUTH = -8,
    EAST = 1,
    WEST = -1,
    NORTH_EAST = NORTH + EAST,
    NORTH_WEST = NORTH + WEST,
    SOUTH_EAST = SOUTH + EAST,
    SOUTH_WEST = SOUTH + WEST
};

typedef struct flags_s{
    uint16_t halfmoves;
    square_t ep_target;
    color_t side_to_move;
    bool can_white_qs_castle;
    bool can_white_ks_castle;
    bool can_black_qs_castle;
    bool can_black_ks_castle;
} flags_t;

typedef uint64_t bb_t;

typedef struct position_s {
    piece_t mailbox[SQUARE_NB]; // TODO: EMPTY NOW
    bb_t pieces[PIECE_NB];
    flags_t flags;

    uint64_t hash_history[GAME_MAX];
    size_t hash_history_count;
} position_t;

// COLORS
static inline color_t color(piece_t piece) {
    return piece >= WHITE_PAWN ? WHITE : BLACK;
}

static inline color_t is_white(piece_t piece) {
    return color(piece) == WHITE;
}

static inline piece_t make_white(piece_t piece) {
    return is_white(piece) ? piece : piece + WHITE_PAWN;
}

static inline color_t side_to_move(position_t *pos) {
    return pos->flags.side_to_move;
}

static inline color_t opposite(color_t side) {
    return side == WHITE ? BLACK : WHITE;
}

static inline bool is_white_move(position_t *pos) {
    return pos->flags.side_to_move == WHITE;
}

static inline bool has_non_pawns(position_t *pos, color_t side) {
    return false;
}

// SQUARES
static inline bool is_square_valid(square_t sq) {
    return sq < SQUARE_NB;
}

static inline uint8_t get_rank(square_t sq) {
    assert(is_square_valid(sq));
    return sq / FILES;
}

static inline uint8_t get_file(square_t sq) {
    assert(is_square_valid(sq));
    return sq % FILES;
}

static inline square_t to_square(uint8_t rank, uint8_t file) {
    return file + rank * FILES;
}

static inline bool is_square_attacked(position_t *pos, square_t sq, color_t by_side) {
    return false;
}

static inline uint8_t dist_rank(square_t a, square_t b) {
    assert(is_square_valid(a));
    assert(is_square_valid(b));
    return abs((int8_t)get_rank(a) - get_rank(b));
}

static inline uint8_t dist_file(square_t a, square_t b) {
    assert(is_square_valid(a));
    assert(is_square_valid(b));
    return abs((int8_t)get_file(a) - get_file(b));
}

static inline uint8_t dist_square(square_t a, square_t b) {
    assert(is_square_valid(a));
    assert(is_square_valid(b));
    uint8_t r = dist_rank(a, b);
    uint8_t f = dist_file(a, b);
    return r > f ? r : f;
}

// Bitboards
static inline square_t bb_first(bb_t bb) {
    assert(bb != 0);
    return __builtin_ctzll(bb);
}

static inline square_t bb_pop(bb_t *bb) {
    square_t sq = bb_first(*bb);
    *bb &= *bb - 1;
    return sq;
}

static inline bb_t square_bb(square_t sq) {
    assert(is_square_valid(sq));
    return (bb_t)1 << sq;
}

static inline void bb_set(bb_t *bb, square_t sq) {
    assert(is_square_valid(sq));
    *bb |= square_bb(sq);
}

static inline void bb_reset(bb_t *bb, square_t sq) {
    assert(is_square_valid(sq));
    *bb &= ~square_bb(sq);
}

static inline bool bb_is_set(bb_t bb, square_t sq) {
    assert(is_square_valid(sq));
    return bb & square_bb(sq);
}

// PIECES
static inline piece_t get_piece(position_t *pos, square_t sq) {
    for (int p = 0; p < PIECE_NB; ++p) {
        if (bb_is_set(pos->pieces[p], sq)) return p;
    }
    return PIECE_NONE;
}

static inline void set_piece(position_t *pos, piece_t piece, square_t sq) {
    pos->pieces[piece] |= 1ULL << sq;
}

static inline piece_type_t type(piece_t piece) {
    return is_white(piece) ? (piece_type_t)(piece - WHITE_PAWN) : (piece_type_t)piece;
}

char piece_to_char(piece_t piece);

static inline int pop_count(int x) {
    int count = 0;
    while (x) {
        count++;
        x &= x - 1;
    }
    return count;
}

// HASH
static inline uint64_t position_hash_peek(position_t *pos) {
    return pos->hash_history[pos->hash_history_count - 1];
}

static inline void position_hash_push(position_t *pos, uint64_t hash) {
    pos->hash_history[pos->hash_history_count++] = hash;
}

static inline uint64_t position_hash_pop(position_t *pos) {
    return pos->hash_history[--pos->hash_history_count];
}

// KING
static inline square_t find_king(position_t *pos, color_t side) {
    return SQUARE_NONE;
}

static inline bool is_king_in_check(position_t *pos, color_t side) {
    return is_square_attacked(pos, find_king(pos, side), opposite(side));
}