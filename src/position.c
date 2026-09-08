#include <stdbool.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>

#include "position.h"

char piece_to_char(piece_t piece) {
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

piece_t char_to_piece(char c)
{
    piece_t piece = PIECE_NONE;
    int sign = islower(c) ? -1 : 1;
    switch (tolower(c))
    {
    case 'p':
        piece = PIECE_PAWN * sign;
        break;
    case 'n':
        piece = PIECE_KNIGHT * sign;
        break;
    case 'b':
        piece = PIECE_BISHOP * sign;
        break;
    case 'r':
        piece = PIECE_ROOK * sign;
        break;
    case 'q':
        piece = PIECE_QUEEN * sign;
        break;
    case 'k':
        piece = PIECE_KING * sign;
        break;
    default:
        piece = PIECE_NONE;
        break;
    }

    return piece;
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
// rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1
void position_set_fen(position_t *pos, const char *fen) {
    if (!pos) return;    

    int8_t board[8][8] = {0};
    int len = strlen(fen);
    int rank = BOARD_RANK_COUNT - 1;
    int file = 0;

    // Доска
    while (*fen != '\0' && *fen != ' ' && rank < BOARD_RANK_COUNT && file < BOARD_FILE_COUNT)
    {
        if(*fen == '/') {
            fen++;
            file = 0;
            rank++;
        }
        if (char_to_piece(*fen) != PIECE_NONE){
            board[rank][file] = char_to_piece(*fen);
            file++;
            fen++;
        }
        if (isdigit(*fen))
        {
            for (int i = 0; i < *fen - '0' && *fen != '\0'; ++i)
            {
                board[rank][file] = PIECE_NONE;
                file++;
                fen++;
            }
        }
    }

    // Очерёдность хода
    fen++;
    pos->flags.side_to_move = (*fen == 'w') ? COLOR_WHITE : COLOR_BLACK;
    fen += 2;

    // Возможность рокировок
    while (*fen != ' ' && *fen != '\0')
    {
        if (*fen == 'K'){
            pos->flags.can_white_ks_castle = true;
            fen++;
        }
        if (*fen == 'Q'){
            pos->flags.can_white_qs_castle = true;
            fen++;
        }
        if (*fen == 'k'){
            pos->flags.can_black_ks_castle = true;
            fen++;
        }
        if (*fen == 'q'){
            pos->flags.can_black_qs_castle = true;
            fen++;
        }
    }
    fen++;

    // Проходимое поле
    square_t ep_target = SQUARE_NONE;
    while (*fen != ' ' && *fen != '\0')
    {
        if (*fen == '-'){
            ep_target = SQUARE_NONE;
            fen++;
        }
        if (isalpha(*fen)){
            ep_target.file = *fen - 'a';
            fen++;
        }
        if (isdigit(*fen)){
            ep_target.rank = *fen - '0' - 1;
            fen++;
        }
    }
    pos->flags.en_passant_target = ep_target;
    fen++;

    // Количество сделанных полуходов
    if (isdigit(*fen))
    {
        pos->flags.half_moves = *fen - '0';
    }

    /*int8_t board[8][8] = {
        { PIECE_ROOK, PIECE_KNIGHT, PIECE_BISHOP, PIECE_QUEEN, PIECE_KING, PIECE_BISHOP, PIECE_KNIGHT, PIECE_ROOK },
        { PIECE_PAWN, PIECE_PAWN, PIECE_PAWN, PIECE_PAWN, PIECE_PAWN, PIECE_PAWN, PIECE_PAWN, PIECE_PAWN },
        { 0 },
        { 0 },
        { 0 },
        { 0 },
        { -PIECE_PAWN, -PIECE_PAWN, -PIECE_PAWN, -PIECE_PAWN, -PIECE_PAWN, -PIECE_PAWN, -PIECE_PAWN, -PIECE_PAWN },
        { -PIECE_ROOK, -PIECE_KNIGHT, -PIECE_BISHOP, -PIECE_QUEEN, -PIECE_KING, -PIECE_BISHOP, -PIECE_KNIGHT, -PIECE_ROOK }
    };*/
    memcpy(pos->board, board, sizeof(board));
}

void position_get_fen(position_t *pos, const char *fen) {

}