#include <stdlib.h>

#include "make_move.h"
#include "position.h"

void make_move(position_t* pos, move_t *move)
{
    // Передвинуть фигуру
    pos->board[move->to.rank][move->to.file] = move->piece;
    pos->board[move->from.rank][move->from.file] = PIECE_NONE;

    // Обновить счетчик полуходов
    pos->flags.half_moves++;

    // Рокировка
    if (move->castle && abs(move->piece) == PIECE_KING)
    {
        if (move->to.file == 2)
        {
            pos->board[move->to.rank][move->to.file + 1] = pos->flags.side_to_move == 1 ? PIECE_ROOK : -PIECE_ROOK;
            pos->board[0][0] = PIECE_NONE;
        }
        else if (move->to.file == BOARD_FILE_COUNT - 2)
        {
            pos->board[move->to.rank][move->to.file - 1] = pos->flags.side_to_move == 1 ? PIECE_ROOK : -PIECE_ROOK;
            pos->board[0][BOARD_FILE_COUNT - 1] = PIECE_NONE;
        }  
    }

    // Отменяем право рокировки, если король или ладья
    if (pos->flags.side_to_move == WHITE)
    {
        if (abs(move->piece) == PIECE_KING)
        {
            pos->flags.can_white_ks_castle = 0;
            pos->flags.can_white_qs_castle = 0;
        }
        else if (abs(move->piece) == PIECE_ROOK && move->from.file == 0)
        {
            pos->flags.can_white_qs_castle = 0;
        }
        else if (abs(move->piece) == PIECE_ROOK && move->from.file == BOARD_FILE_COUNT - 1)
        {
            pos->flags.can_white_ks_castle = 0;
        }
    }

    else
    {
        if (abs(move->piece) == PIECE_KING)
        {
            pos->flags.can_black_ks_castle = 0;
            pos->flags.can_black_qs_castle = 0;
        }
        else if (abs(move->piece) == PIECE_ROOK && move->from.file == 0)
        {
            pos->flags.can_black_qs_castle = 0;
        }
        else if (abs(move->piece) == PIECE_ROOK && move->from.file == BOARD_FILE_COUNT - 1)
        {
            pos->flags.can_black_ks_castle = 0;
        }
    }

    // Взятие на проходе
    if (move->en_passant && abs(move->piece) == PIECE_PAWN)
    {
        if (pos->flags.side_to_move == 1)
        {
            pos->board[move->to.rank - 1][move->to.file] = PIECE_NONE;
        }
        else
        {
            pos->board[move->to.rank + 1][move->to.file] = PIECE_NONE;
        }
    }

    // Обновляем возможность взятия на проходе
    if (abs(move->piece) == PIECE_PAWN && move->from.file + 2 == move->to.file)
    {
        pos->flags.en_passant_target.rank = move->to.rank;
        pos->flags.en_passant_target.file = move->to.file - 1;
    }
    else if (abs(move->piece) == PIECE_PAWN && move->from.file - 2 == move->to.file)
    {
        pos->flags.en_passant_target.rank = move->to.rank;
        pos->flags.en_passant_target.file = move->to.file + 1;
    }
    else
    {
        pos->flags.en_passant_target.file = -1;
        pos->flags.en_passant_target.rank = -1;
    }

    // Проведение пешки
    if (abs(move->piece) == PIECE_PAWN && move->to.rank == BOARD_FILE_COUNT - 1)
    {
        pos->board[move->to.rank][move->to.file] = move->promote_to;
    }
    
    // Чередование игрока
    pos->flags.side_to_move = -pos->flags.side_to_move;
}

void unmake_move(position_t *pos, position_flags_t old_flags, move_t* move) {
    // Передвинуть фигуру
    pos->board[move->to.rank][move->to.file] = move->capture;
    pos->board[move->from.rank][move->from.file] = move->piece;

    pos->flags = old_flags;
}