#include <string.h>

#include "position.h"

void position_init(position_t *pos) {
    pos->side_to_move = WHITE;

    int8_t board[8][8] = {
        { PIECE_ROOK, PIECE_KNIGHT, PIECE_BISHOP, PIECE_QUEEN, PIECE_KING, PIECE_BISHOP, PIECE_KNIGHT, PIECE_ROOK },
        { PIECE_PAWN, PIECE_PAWN, PIECE_PAWN, PIECE_PAWN, PIECE_PAWN, PIECE_PAWN, PIECE_PAWN, PIECE_PAWN },
        { 0 },
        { 0 },
        { 0 },
        { 0 },
        { -PIECE_PAWN, -PIECE_PAWN, -PIECE_PAWN, -PIECE_PAWN, -PIECE_PAWN, -PIECE_PAWN, -PIECE_PAWN, -PIECE_PAWN },
        { -PIECE_ROOK, -PIECE_KNIGHT, -PIECE_BISHOP, -PIECE_QUEEN, -PIECE_KING, -PIECE_BISHOP, -PIECE_KNIGHT, -PIECE_ROOK }
    };
    memcpy(pos->board, board, sizeof(board));
}