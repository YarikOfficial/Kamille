#pragma once

#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>

#define BOARD_FILE_COUNT 8
#define BOARD_RANK_COUNT 8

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

#define SQUARE_NONE (square_t){.rank = -1, .file = -1}

#define WHITE_PAWN_PROMOTION_RANK 7
#define BLACK_PAWN_PROMOTION_RANK 0

#define WHITE_PAWN_START_RANK 1
#define BLACK_PAWN_START_RANK 6

#define DIRECTIONS_COUNT 8
#define KNIGHT_OFFSETS_COUNT 8
#define DIRECTIONS_SEP 4

#define FEN_STARTPOS "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"
#define FEN_TOKEN_DELIM " "

#define COLOR_COUNT 2
#define PIECE_COUNT 7

#define GAME_LENGTH_LIMIT 256

typedef enum : int8_t {
    COLOR_BLACK = -1,
    COLOR_NONE = 0,
    COLOR_WHITE = 1
} color_t;

typedef enum : int8_t {
    PIECE_NONE,
    PIECE_PAWN,
    PIECE_KNIGHT,
    PIECE_BISHOP,
    PIECE_ROOK,
    PIECE_QUEEN,
    PIECE_KING,
} piece_t;

typedef struct square_s {
    int8_t rank; // Строка
    int8_t file; // Столбец
} square_t;

typedef struct position_flags_s{
    uint32_t half_moves;
    square_t en_passant_target;
    int8_t side_to_move; // -1 or +1 
    bool can_white_qs_castle : 1;
    bool can_white_ks_castle : 1;
    bool can_black_qs_castle : 1;
    bool can_black_ks_castle : 1;
} position_flags_t;

typedef struct position_s {
    position_flags_t flags;
    int8_t board[BOARD_RANK_COUNT][BOARD_FILE_COUNT];

    uint64_t hash_history[GAME_LENGTH_LIMIT];
    int hash_history_count;

    square_t kings[COLOR_COUNT];
} position_t;

typedef struct {
    const char *str;
    int pos;
    int len;
} token_t;

void position_print_board(position_t *pos);
void position_print_flags(position_t *pos);
void print_position(position_t *pos);

void position_set_fen(position_t *pos, const char *fen);

char piece_to_char(piece_t piece);
piece_t char_to_piece(char c);

square_t find_king(position_t *pos, color_t side);

bool is_square_attacked(position_t *pos, square_t square, color_t by_side);

static inline uint64_t position_hash_peek(position_t *pos) {
    return pos->hash_history[pos->hash_history_count - 1];
}

static inline void position_hash_push(position_t *pos, uint64_t hash) {
    pos->hash_history[pos->hash_history_count++] = hash;
}

static inline uint64_t position_hash_pop(position_t *pos) {
    return pos->hash_history[--pos->hash_history_count];
}

static inline piece_t type(piece_t piece) {
    return abs(piece);
}

static inline color_t color(piece_t piece) {
    return type(piece) == PIECE_NONE ? COLOR_NONE : piece > 0 ? COLOR_WHITE : COLOR_BLACK;
}

static inline color_t is_white(piece_t piece) {
    return color(piece) == COLOR_WHITE;
}

static inline bool match_color(piece_t a, piece_t b) {
    return color(a) == color(b);
}

static inline piece_t get_piece(position_t *pos, square_t square) {
    return pos->board[square.rank][square.file];
}

static inline void set_piece(position_t *pos, square_t square, piece_t piece) {
    pos->board[square.rank][square.file] = piece;
}

static inline bool match_piece(piece_t a, piece_t b) {
    return type(a) == type(b);
}

static inline bool match_square(square_t a, square_t b) {
    return (a.rank == b.rank) && (a.file == b.file);
}

static inline bool is_square_on_board(square_t square) {
    return square.rank >= 0 && square.rank < BOARD_RANK_COUNT &&
           square.file >= 0 && square.file < BOARD_FILE_COUNT;
}

static inline bool is_white_move(position_t *pos) {
    return pos->flags.side_to_move == COLOR_WHITE;
}

static inline color_t side_to_move(position_t *pos) {
    return pos->flags.side_to_move;
}

static inline color_t opposite(color_t side) {
    return side == COLOR_WHITE ? COLOR_BLACK : COLOR_WHITE;
}

static inline bool is_alpha(char c) {
    return  (c >= 'a' && c <= 'z') ||
            (c >= 'A' && c <= 'Z') ||
            c == '_';
}

static inline bool is_digit(char c) {
    return c >= '0' && c <= '9';
}

static inline bool is_alpha_numeric(char c) {
    return is_alpha(c) || is_digit(c);
}

static inline void fen_parse_error(const char *msg) {
    fprintf(stderr, "FEN parse error: %s\n", msg);
}