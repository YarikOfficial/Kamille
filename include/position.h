#pragma once

#include <stdint.h>
#include <stdbool.h>

#define BOARD_FILES 8
#define BOARD_RANKS 8
#define SQUARE_COUNT (BOARD_FILES * BOARD_RANKS)

#define WHITE_KING (square_t){.rank = 0, .file = 4}
#define BLACK_KING (square_t){.rank = 7, .file = 4}

#define WHITE_KS_KING_CASTLE (square_t){.rank = 0, .file = 6}
#define WHITE_QS_KING_CASTLE (square_t){.rank = 0, .file = 2}
#define BLACK_KS_KING_CASTLE (square_t){.rank = 7, .file = 6}
#define BLACK_QS_KING_CASTLE (square_t){.rank = 7, .file = 2}

#define WHITE_KS_ROOK_CASTLE (square_t){.rank = 0, .file = 5}
#define WHITE_QS_ROOK_CASTLE (square_t){.rank = 0, .file = 3}
#define BLACK_KS_ROOK_CASTLE (square_t){.rank = 7, .file = 5}
#define BLACK_QS_ROOK_CASTLE (square_t){.rank = 7, .file = 3}

#define WHITE_KS_ROOK (square_t){.rank = 0, .file = 7}
#define WHITE_QS_ROOK (square_t){.rank = 0, .file = 0}
#define BLACK_KS_ROOK (square_t){.rank = 7, .file = 7}
#define BLACK_QS_ROOK (square_t){.rank = 7, .file = 0}

#define SQUARE_NONE ((square_t){.rank = -1, .file = -1})

#define WHITE_PAWN_PROMOTION_RANK 7
#define BLACK_PAWN_PROMOTION_RANK 0

#define WHITE_PAWN_START_RANK 1
#define BLACK_PAWN_START_RANK 6

#define DIRECTIONS_COUNT 8
#define KNIGHT_OFFSETS_COUNT 8
#define DIRECTIONS_SEP 4

#define GAME_MAX 18000
#define MOVES_MAX 256

typedef enum : int8_t {
    PIECE_BLACK_PAWN,
    PIECE_BLACK_KNIGHT,
    PIECE_BLACK_BISHOP,
    PIECE_BLACK_ROOK,
    PIECE_BLACK_QUEEN,
    PIECE_BLACK_KING,
    PIECE_WHITE_PAWN,
    PIECE_WHITE_KNIGHT,
    PIECE_WHITE_BISHOP,
    PIECE_WHITE_ROOK,
    PIECE_WHITE_QUEEN,
    PIECE_WHITE_KING,
    PIECE_COUNT
} piece_t;

typedef struct square_s {
    int8_t rank; // Строка
    int8_t file; // Столбец
} square_t;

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

// PRINT
char piece_to_char(piece_t piece);
void position_print_board(position_t *pos);
void position_print_flags(position_t *pos);
void print_position(position_t *pos);

// PIECES
// static inline piece_t type(piece_t piece) {
//     return abs(piece);
// }

// static inline piece_t get_piece(position_t *pos, square_t square) {
//     return pos->board[square.rank * BOARD_FILES + square.file];
// }

// static inline void set_piece(position_t *pos, square_t square, piece_t piece) {
//     pos->board[square.rank * BOARD_FILES + square.file] = piece;
// }

// static inline bool match_piece(piece_t a, piece_t b) {
//     return type(a) == type(b);
// }

// static inline bool is_empty(position_t *pos, square_t square) {
//     return match_piece(get_piece(pos, square), PIECE_NONE);
// }

// static inline bool is_empty_rf(position_t *pos, int rank, int file) {
//     return match_piece(get_piece(pos, (square_t){rank, file}), PIECE_NONE);
// }

// static inline void set_empty(position_t *pos, int rank, int file) {
//     set_piece(pos, (square_t){rank, file}, PIECE_NONE);
// }

// COLORS
// static inline color_t color(piece_t piece) {
//     return type(piece) == PIECE_NONE ? COLOR_NONE : piece > 0 ? COLOR_WHITE : COLOR_BLACK;
// }

// static inline color_t is_white(piece_t piece) {
//     return color(piece) == COLOR_WHITE;
// }

// static inline bool match_color(piece_t a, piece_t b) {
//     return color(a) == color(b);
// }

// static inline color_t side_to_move(position_t *pos) {
//     return pos->flags.side_to_move;
// }

// static inline color_t opposite(color_t side) {
//     return side == COLOR_WHITE ? COLOR_BLACK : COLOR_WHITE;
// }

// static inline bool is_white_move(position_t *pos) {
//     return pos->flags.side_to_move == COLOR_WHITE;
// }

// SQUARES
// bool is_square_attacked(position_t *pos, square_t square, color_t by_side);

// static inline bool is_square_on_board(square_t square) {
//     return square.rank >= 0 && square.rank < BOARD_RANKS &&
//            square.file >= 0 && square.file < BOARD_FILES;
// }

// static inline bool match_square(square_t a, square_t b) {
//     return (a.rank == b.rank) && (a.file == b.file);
// }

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
// static inline square_t find_king(position_t *pos, color_t side) {
//     return pos->kings[side == COLOR_WHITE];
// }

// static inline bool is_king_in_check(position_t *pos, color_t side) {
//     return is_square_attacked(pos, find_king(pos, side), opposite(side));
// }
