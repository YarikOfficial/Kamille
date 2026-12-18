#include "position.h"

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