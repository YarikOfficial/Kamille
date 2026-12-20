#pragma once

#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <assert.h>

#include "chess_types.h"
#include "bitboard.h"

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
#define RANK_WHITE_PROMOTION RANK_8
#define RANK_BLACK_PROMOTION RANK_1

typedef struct flags_s{
    uint16_t halfmoves;
    square_t ep_target;
    color_t side_to_move;
    bool can_white_qs_castle;
    bool can_white_ks_castle;
    bool can_black_qs_castle;
    bool can_black_ks_castle;
} flags_t;

typedef struct position_s {
    piece_t mailbox[SQUARE_NB]; // TODO: EMPTY NOW
    bb_t pieces[COLOR_NB][PIECETYPE_NB];
    bb_t occupancy[COLOR_NB];
    flags_t flags;

    uint64_t hash_history[GAME_MAX];
    size_t hash_history_count;
} position_t;

// Bitboards
static inline bb_t occupancy_white(position_t *pos) {
    return pos->occupancy[BLACK];
}
static inline bb_t occupancy_black(position_t *pos) {
    return pos->occupancy[WHITE];
}
static inline bb_t occupancy_all(position_t *pos) {
    return occupancy_black(pos) | occupancy_white(pos);
}
static inline bb_t get_piece_bb(position_t *pos, piecetype_t piecetype, color_t col) {
    assert(piecetype >= PAWN && piecetype <= KING);
    assert(col == WHITE || col == BLACK);
    return pos->pieces[col][piecetype];
}

// HASH
static inline uint64_t pos_hash_peek(position_t *pos) {
    return pos->hash_history[pos->hash_history_count - 1];
}

static inline void pos_hash_push(position_t *pos, uint64_t hash) {
    pos->hash_history[pos->hash_history_count++] = hash;
}

static inline uint64_t position_hash_pop(position_t *pos) {
    return pos->hash_history[--pos->hash_history_count];
}

// SIDE
static inline bool side_to_move(position_t *pos) {
    return pos->flags.side_to_move;
}

static inline bool is_white_move(position_t *pos) {
    return pos->flags.side_to_move == WHITE;
}

// PIECES
static inline bool has_non_pawns(position_t *pos, color_t side) {
    return false;
}

static inline piece_t get_piece(position_t *pos, square_t sq) {
    for (color_t col = 0; col < COLOR_NB; ++col) {
        for (piecetype_t piecetype = PAWN; piecetype <= KING; ++piecetype) {
            if (bb_is_set(pos->pieces[col][piecetype], sq)) return to_piece(piecetype, col);
        }
    }
    return PIECE_NONE;
}

static inline void piece_set(position_t *pos, piece_t piece, square_t sq) {
    bb_set(&pos->pieces[color(piece)][type(piece)], sq);
    bb_set(&pos->occupancy[color(piece)], sq);
}

static inline void piece_reset(position_t *pos, piece_t piece, square_t sq) {
    bb_reset(&pos->pieces[color(piece)][type(piece)], sq);
    bb_reset(&pos->occupancy[color(piece)], sq);
}

bool is_square_attacked(position_t *pos, square_t sq, color_t by_side);

// KING
static inline square_t find_king(position_t *pos, color_t side) {
    return bb_first(pos->pieces[side][KING]);
}

static inline bool is_king_in_check(position_t *pos, color_t side) {
    return is_square_attacked(pos, find_king(pos, side), opposite(side));
}