#include <limits.h>

#include "evaluate.h"
#include "position.h"

int calc_king_pst(int phase, int rank, int file, piece_t piece)
{
    int mg_pst = king_mg_pst[pst_rank(rank, color(piece))][file];
    int eg_pst = king_eg_pst[pst_rank(rank, color(piece))][file];

    return (eg_pst * (MAX_PHASE - phase) + mg_pst * phase) / MAX_PHASE;
}

static int pieces(position_t *pos) {
    int eval = 0;
    int phase = 0;
    int king_mg = 0, king_eg = 0;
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
            phase += VALUE_KNIGHT;
            break;
        case PIECE_BISHOP:
            piece_value = VALUE_BISHOP + bishop_pst[pst_rank(rank, color(piece))][file];;
            phase += VALUE_BISHOP;
            break;
        case PIECE_ROOK:
            piece_value = VALUE_ROOK + rook_pst[pst_rank(rank, color(piece))][file];;
            phase += VALUE_ROOK;
            break;
        case PIECE_QUEEN:
            piece_value = VALUE_QUEEN + queen_pst[pst_rank(rank, color(piece))][file];;
            phase += VALUE_QUEEN;
            break;
        case PIECE_KING:
            // Черные и белые вносят вклад
            king_mg += color(piece) * king_mg_pst[pst_rank(rank, color(piece))][file];
            king_eg += color(piece) * king_eg_pst[pst_rank(rank, color(piece))][file];
            break;
        default:
            break;
        }

        if (color(piece) == COLOR_BLACK) piece_value = -piece_value;

        eval += piece_value;
    }}

    if (phase > MAX_PHASE) phase = MAX_PHASE;
    eval += (king_eg * (MAX_PHASE - phase) + king_mg * phase) / MAX_PHASE;
    
    return eval;
}

int evaluate(position_t *pos) {
    int eval = 0;

    eval += pieces(pos);

    return eval;
}