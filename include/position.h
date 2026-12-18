#pragma once

#include <stdint.h>
#include <stdbool.h>

#define FILES 8
#define RANKS 8

#define GAME_MAX 18000
#define MOVES_MAX 256

typedef enum : uint8_t {
    BLACK,
    WHITE,
    COLOR_COUNT,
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
    PIECE_COUNT,
    PIECE_NONE
} piece_t;

typedef int8_t square_t;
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

typedef struct flags_s{
    uint16_t halfmoves;
    square_t ep_target;
    int8_t side_to_move; // -1 or +1 
    bool can_white_qs_castle;
    bool can_white_ks_castle;
    bool can_black_qs_castle;
    bool can_black_ks_castle;
} flags_t;

typedef struct position_s {
    // int8_t board[BOARD_RANKS * BOARD_FILES];
    uint64_t pieces[PIECE_COUNT];
    flags_t flags;

    uint64_t hash_history[GAME_MAX];
    int hash_history_count;
} position_t;

// PIECES
static inline piece_t get_piece(position_t *pos, square_t sq) {
    for (int p = 0; p < PIECE_COUNT; ++p) {
        if (pos->pieces[p] & (1ULL << sq)) return p;
    }
    return PIECE_NONE;
}

static inline void set_piece(position_t *pos, piece_t piece, square_t sq) {
    pos->pieces[piece] |= 1ULL << sq;
}

char piece_to_char(piece_t piece);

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
static inline uint8_t get_rank(square_t square) {
    return square / FILES;
}

static inline uint8_t get_file(square_t square) {
    return square % FILES;
}

static inline square_t to_square(uint8_t rank, uint8_t file) {
    return file + rank * FILES;
}

static inline bool is_square_attacked(position_t *pos, square_t square, color_t by_side) {
    return false;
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