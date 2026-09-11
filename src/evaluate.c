#include <limits.h>

#include "evaluate.h"

int evaluate(position_t *pos) {
    int eval = 0;
    for (int rank = 0; rank < BOARD_RANK_COUNT; ++rank) {
    for (int file = 0; file < BOARD_FILE_COUNT; ++file)
    {
        if (type(get_piece(pos, (square_t){rank, file})) == PIECE_NONE) continue;

        int piece_value = 0;
        switch (type(get_piece(pos, (square_t){rank, file})))
        {
        case PIECE_PAWN:
            piece_value = VALUE_PAWN;
            break;
        case PIECE_KNIGHT:
            piece_value = VALUE_KNIGHT;
            break;
        case PIECE_BISHOP:
            piece_value = VALUE_BISHOP;
            break;
        case PIECE_ROOK:
            piece_value = VALUE_ROOK;
            break;
        case PIECE_QUEEN:
            piece_value = VALUE_QUEEN;
            break;
        case PIECE_KING:
            piece_value = VALUE_MATE;
            break;
        default:
            break;
        }

        if (color(get_piece(pos, (square_t){rank, file})) == COLOR_BLACK) piece_value = -piece_value;

        eval += piece_value;
    }}
    
    return eval;
}