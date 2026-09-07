#pragma once

#include <stdint.h>
#include <stdbool.h>

#define BOARD_FILE_COUNT 8
#define BOARD_RANK_COUNT 8

#define BLACK -1
#define WHITE 1

typedef enum : int8_t {
    PIECE_NONE,
    PIECE_PAWN,
    PIECE_KNIGHT,
    PIECE_BISHOP,
    PIECE_ROOK,
    PIECE_QUEEN,
    PIECE_KING
} piece_t;

typedef struct square_s {
    int8_t rank; // Строка
    int8_t file; // Столбец
} square_t;

typedef struct position_flags_s{
    int8_t side_to_move; // -1 or +1 
    uint64_t half_moves;
    square_t en_passant_target;
    bool can_white_qs_castle : 1;
    bool can_white_ks_castle : 1;
    bool can_black_qs_castle : 1;
    bool can_black_ks_castle : 1;
} position_flags_t;

typedef struct position_s {
    position_flags_t flags;
    int8_t board[BOARD_RANK_COUNT][BOARD_FILE_COUNT];
} position_t;

void position_init(position_t *pos);