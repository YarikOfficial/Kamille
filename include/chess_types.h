#pragma once

#include <stdint.h>
#include <assert.h>
#include <stdbool.h>
#include <stdlib.h>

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
    PIECETYPE_NB,
} piecetype_t;

typedef uint8_t square_t;
typedef int8_t direction_t;
#define SQUARE_NONE ((square_t)(-1))

enum {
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

enum {
    RANK_1,
    RANK_2,
    RANK_3,
    RANK_4,
    RANK_5,
    RANK_6,
    RANK_7,
    RANK_8,
    RANK_NB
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
    FILE_NB
};

static const int center_distance[64] = {
  3, 3, 3, 3, 3, 3, 3, 3,
  3, 2, 2, 2, 2, 2, 2, 3,
  3, 2, 1, 1, 1, 1, 2, 3,
  3, 2, 1, 0, 0, 1, 2, 3,
  3, 2, 1, 0, 0, 1, 2, 3,
  3, 2, 1, 1, 1, 1, 2, 3,
  3, 2, 2, 2, 2, 2, 2, 3,
  3, 3, 3, 3, 3, 3, 3, 3
};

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

static inline color_t opposite(color_t side) {
    return side == WHITE ? BLACK : WHITE;
}
// SQUARES
static inline bool is_rank_valid(uint8_t rank) {
    return rank < RANK_NB;
}
static inline bool is_file_valid(uint8_t file) {
    return file < FILE_NB;
}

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

static inline uint8_t cmd(square_t a) {
    return center_distance[a];
}

static inline uint8_t md(square_t a, square_t b) {
    return dist_rank(a, b) + dist_file(a, b);
}

// PIECES
char piece_to_char(piece_t piece);

static inline piece_t to_piece(piecetype_t piecetype, color_t col) {
    assert(piecetype >= PAWN && piecetype <= KING);
    return col == WHITE ? (piece_t)piecetype + WHITE_PAWN : (piece_t)piecetype;
}

static inline piecetype_t type(piece_t piece) {
    return is_white(piece) ? (piecetype_t)(piece - WHITE_PAWN) : (piecetype_t)piece;
}
