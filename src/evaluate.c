#include <limits.h>

#include "evaluate.h"
#include "position.h"

static int material(position_t *pos) {
    int eval = 0;
    for (int rank = 0; rank < BOARD_RANK_COUNT; ++rank) {
    for (int file = 0; file < BOARD_FILE_COUNT; ++file)
    {
        piece_t piece = get_piece(pos, (square_t){rank, file});
        if (match_piece(piece, PIECE_NONE)) continue;

        int piece_value = 0;
        switch (type(piece))
        {
        case PIECE_PAWN:
            piece_value = VALUE_PAWN + pawn_pst[pst_rank(rank, color(piece))][file];
            break;
        case PIECE_KNIGHT:
            piece_value = VALUE_KNIGHT + knight_pst[pst_rank(rank, color(piece))][file];;
            break;
        case PIECE_BISHOP:
            piece_value = VALUE_BISHOP + bishop_pst[pst_rank(rank, color(piece))][file];;
            break;
        case PIECE_ROOK:
            piece_value = VALUE_ROOK + rook_pst[pst_rank(rank, color(piece))][file];;
            break;
        case PIECE_QUEEN:
            piece_value = VALUE_QUEEN + queen_pst[pst_rank(rank, color(piece))][file];;
            break;
        case PIECE_KING:
            piece_value = VALUE_MATE + king_mg_pst[pst_rank(rank, color(piece))][file];;
            break;
        default:
            break;
        }

        if (color(piece) == COLOR_BLACK) piece_value = -piece_value;

        eval += piece_value;
    }}
    
    return eval;
}

int evaluate(position_t *pos) {
    int eval = 0;

    eval += material(pos);

    return eval;
}