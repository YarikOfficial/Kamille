#include <stdlib.h>

#include "make_move.h"
#include "position.h"

static piece_t check_square(position_t *pos, square_t square) {
    return pos->board[square.rank][square.file];
}

static bool match_piece(piece_t a, piece_t b) {
    return abs(a) == abs(b);
}

static bool match_square(square_t a, square_t b) {
    return a.rank == b.rank && a.file == b.file;
}

static void set_piece(position_t *pos, square_t square, piece_t piece) {
    pos->board[square.rank][square.file] = piece;
}

static void move_piece(position_t *pos, square_t from, square_t to, piece_t piece) {
    set_piece(pos, to, piece);
    set_piece(pos, from, PIECE_NONE);
}

static bool is_white_move(position_t *pos) {
    return pos->side_to_move == WHITE;
}

void castle(position_t *pos, move_t *move) 
{
    if (!move->castle) return;
    if (!match_piece(move->piece, PIECE_KING)) return;

    // Двигаем ладью
    if (match_square(move->to, WHITE_KS_KING_CASTLE))
        move_piece(pos, WHITE_KS_ROOK, WHITE_KS_ROOK_CASTLE, check_square(pos, WHITE_KS_ROOK));
    else if (match_square(move->to, WHITE_QS_KING_CASTLE))
        move_piece(pos, WHITE_QS_ROOK, WHITE_QS_ROOK_CASTLE, check_square(pos, WHITE_QS_ROOK));
    else if (match_square(move->to, BLACK_KS_KING_CASTLE))
        move_piece(pos, BLACK_KS_ROOK, BLACK_KS_ROOK_CASTLE, check_square(pos, BLACK_KS_ROOK));
    else if (match_square(move->to, BLACK_QS_KING_CASTLE))
        move_piece(pos, BLACK_QS_ROOK, BLACK_QS_ROOK_CASTLE, check_square(pos, BLACK_QS_ROOK));

    // Отменяем право рокировки, если король или ладья
    if (is_white_move(pos))
    {
        if (match_piece(move->piece, PIECE_KING))
        {
            pos->flags.can_white_ks_castle = 0;
            pos->flags.can_white_qs_castle = 0;
        }
        else if (match_piece(move->piece, PIECE_ROOK) && match_square(move->from, WHITE_QS_ROOK))
            pos->can_white_qs_castle = 0;
        else if (match_piece(move->piece, PIECE_ROOK) && match_square(move->from, WHITE_KS_ROOK))
            pos->can_white_ks_castle = 0;
    }
    else
    {
        if (match_piece(move->piece, PIECE_KING))
        {
            pos->flags.can_black_ks_castle = 0;
            pos->flags.can_black_qs_castle = 0;
        }
        else if (match_piece(move->piece, PIECE_ROOK) && match_square(move->from, BLACK_QS_ROOK))
            pos->can_black_qs_castle = 0;
        else if (match_piece(move->piece, PIECE_ROOK) && match_square(move->from, BLACK_KS_ROOK))
            pos->can_black_ks_castle = 0;
    }
}

void en_passant(position_t *pos, move_t *move) 
{
    // Убираем старую цель взятия на проходе
    pos->en_passant_target.rank = -1;
    pos->en_passant_target.file = -1;

    if (move->en_passant) return;
    if (!match_piece(move->piece, PIECE_PAWN)) return;

    // Удаляем взятую на проходе пешку
    if (is_white_move(pos)) pos->board[move->to.rank - 1][move->to.file] = PIECE_NONE;
    else                    pos->board[move->to.rank + 1][move->to.file] = PIECE_NONE;

    // Создаем цель при двойном ходе
    if (abs(move->from.file - move->to.file) == 2)
    {
        if (is_white_move(pos)) {
            pos->en_passant_target.rank = move->to.rank;
            pos->en_passant_target.file = move->to.file - 1;
        }
        else {
            pos->en_passant_target.rank = move->to.rank;
            pos->en_passant_target.file = move->to.file + 1;
        }
    }
}

void promote(position_t *pos, move_t *move)
{
    if (!match_piece(move->piece, PIECE_PAWN)) return;
    if (move->to.rank != WHITE_PROMOTION_RANK && pos->side_to_move != WHITE) return;
    if (move->to.rank != BLACK_PROMOTION_RANK && pos->side_to_move != BLACK) return;

    pos->board[move->to.rank][move->to.file] = move->promote_to;
}

void ply_count(position_t *pos, move_t *move)
{
    if (match_piece(move->piece, PIECE_PAWN)) pos->half_moves = 0;
    if (!match_piece(move->capture, PIECE_NONE)) pos->half_moves = 0;

    pos->half_moves++;
}

void make_move(position_t *pos, move_t *move)
{
    // Передвинуть фигуру
    move_piece(pos, move->from, move->to, move->piece);

    // Рокировка
    castle(pos, move);

    // Взятие на проходе
    en_passant(pos, move);

    // Проведение пешки
    promote(pos, move);

    // Обновить счетчик полуходов
    ply_count(pos, move);
    
    // Чередование игрока
    pos->flags.side_to_move = -pos->flags.side_to_move;
}

void unmake_move(position_t *pos, move_t *move) 
{

    pos->flags = old_flags;
}