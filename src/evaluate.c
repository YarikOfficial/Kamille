#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

#include "evaluate.h"

int evaluate(position_t *pos) {
    int eval = 0;
    for (int rank = 0; rank < BOARD_RANK_COUNT; ++rank)
    for (int file = 0; file < BOARD_FILE_COUNT; ++file)
    {
        if (pos->board[rank][file] == 0) continue;

        int piece_value = 0;
        switch (abs(pos->board[rank][file]))
        {
        case PIECE_PAWN:
            piece_value = 100;
            break;
        case PIECE_KNIGHT:
            piece_value = 300;
            break;
        case PIECE_BISHOP:
            piece_value = 300;
            break;
        case PIECE_ROOK:
            piece_value = 500;
            break;
        case PIECE_QUEEN:
            piece_value = 900;
            break;
        case PIECE_KING:
            piece_value = 0;
            break;
        default:
            break;
        }

        if (pos->board[rank][file] < 0) piece_value = -piece_value;

        eval += piece_value;
    }

    printf("Eval: %d\n", eval);
    
    return eval;
}