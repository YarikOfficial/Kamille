#include "position.h"
#include "bitboard.h"
#include "chess_types.h"

char piece_to_char(piece_t piece) {
    char c;
    switch (piece)
    {
    case BLACK_PAWN:
        c = 'p';
        break;
    case BLACK_KNIGHT:
        c = 'n';
        break;
    case BLACK_BISHOP:
        c = 'b';
        break;
    case BLACK_ROOK:
        c = 'r';
        break;
    case BLACK_QUEEN:
        c = 'q';
        break;
    case BLACK_KING:
        c = 'k';
        break;
    case WHITE_PAWN:
        c = 'P';
        break;
    case WHITE_KNIGHT:
        c = 'N';
        break;
    case WHITE_BISHOP:
        c = 'B';
        break;
    case WHITE_ROOK:
        c = 'R';
        break;
    case WHITE_QUEEN:
        c = 'Q';
        break;
    case WHITE_KING:
        c = 'K';
        break;
    default:
        c = '-';
        break;
    }

    return c;
}

bool is_square_attacked(position_t *pos, square_t sq, color_t by_side) {
    assert(is_square_valid(sq));
    assert(by_side == WHITE || by_side == BLACK);

    bb_t occupancy = occupancy_all(pos);

    if (bb_attacks_pawn(sq, opposite(by_side)) & pos->pieces[by_side][PAWN])
        return true;

    if (bb_attacks_knight(sq) & pos->pieces[by_side][KNIGHT])
        return true;

    if (bb_attacks_king(sq) & pos->pieces[by_side][KING])
        return true;

    bb_t bishops_queens = pos->pieces[by_side][BISHOP] | pos->pieces[by_side][QUEEN];
    if (bb_attacks_bishop(sq, occupancy) & bishops_queens)
        return true;

    bb_t rooks_queens = pos->pieces[by_side][ROOK] | pos->pieces[by_side][QUEEN];
    if(bb_attacks_rook(sq, occupancy) & rooks_queens)
        return true;

    return false;
}