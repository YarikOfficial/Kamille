#include <string.h>
#include <stdio.h>
#include <ctype.h>

#include "position.h"

static char piece_to_char(piece_t piece) {
    char c = ' ';
    switch (type(piece))
    {
    case PIECE_PAWN:
        c = 'p';
        break;
    case PIECE_KNIGHT:
        c = 'n';
        break;
    case PIECE_BISHOP:
        c = 'b';
        break;
    case PIECE_ROOK:
        c = 'r';
        break;
    case PIECE_QUEEN:
        c = 'q';
        break;
    case PIECE_KING:
        c = 'k';
        break;
    default:
        c = '-';
        break;
    }

    if (color(piece) == COLOR_WHITE) 
        c = toupper(c);

    return c;
}

void position_print(position_t *pos) {
    printf("\n");
    for (int rank = BOARD_RANK_COUNT - 1; rank >= 0; --rank) {
        for (int file = 0; file < BOARD_FILE_COUNT; ++file)
        {
            square_t square = {.rank = rank, .file = file};
            char piece = piece_to_char(get_piece(pos, square));
            printf("%c", piece);
        }
        printf("\n");
    }
    printf("\n");
}

void position_set_fen(position_t *pos, const char *fen) {
    if (!pos) return;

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