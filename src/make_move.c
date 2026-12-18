#include <stdlib.h>

#include "make_move.h"
#include "position.h"
#include "zobrist.h"

static void move_piece(position_t *pos, square_t from, square_t to, piece_t piece) {
    pos->pieces[piece] |= 1ULL << to;
    pos->pieces[piece] &= ~(1ULL << from);
}

static void unmove_piece(position_t *pos, square_t from, square_t to, piece_t piece, piece_t capture) {
    pos->pieces[piece] |= 1ULL << from;
    pos->pieces[piece] &= ~(1ULL << to);
    pos->pieces[capture] |= 1ULL << to;
}

static void update_castle_rights(position_t *pos, move_t *move) {
    // Отменяем право рокировки, если король или ладья
    if (move->piece ==  WHITE_KING) {
        pos->flags.can_white_ks_castle = 0;
        pos->flags.can_white_qs_castle = 0;
    }
    else if (move->piece == WHITE_ROOK && move->from == POS_WHITE_QS_ROOK)
        pos->flags.can_white_qs_castle = 0;
    else if (move->piece == WHITE_ROOK && move->from == POS_WHITE_KS_ROOK)
        pos->flags.can_white_ks_castle = 0;

    if (move->piece == BLACK_KING) {
        pos->flags.can_black_ks_castle = 0;
        pos->flags.can_black_qs_castle = 0;
    }
    else if (move->piece == BLACK_ROOK && move->from == POS_BLACK_QS_ROOK)
        pos->flags.can_black_qs_castle = 0;
    else if (move->piece == BLACK_ROOK && move->from == POS_BLACK_KS_ROOK)
        pos->flags.can_black_ks_castle = 0;

    // Отменяем право рокировки, если ладью съели
    if (move->capture == WHITE_ROOK) {
        if (move->to == POS_WHITE_KS_ROOK)
            pos->flags.can_white_ks_castle = false;
        else if (move->to == POS_WHITE_QS_ROOK)
            pos->flags.can_white_qs_castle = false;
    }
    else if (move->capture == BLACK_ROOK) {
        if (move->to == POS_BLACK_KS_ROOK)
            pos->flags.can_black_ks_castle = false;
        else if (move->to == POS_BLACK_QS_ROOK)
            pos->flags.can_black_qs_castle = false;
    }
}

static void castle(position_t *pos, move_t *move) 
{
    if (!move->castle) return;
    if (move->piece != WHITE_KING && move->piece != BLACK_KING) return;

    // Двигаем ладью
    if (move->to == POS_WHITE_KS_CASTLE_KING)
        move_piece(pos, POS_WHITE_KS_ROOK, POS_WHITE_KS_CASTLE_ROOK, WHITE_ROOK);
    else if (move->to == POS_WHITE_QS_CASTLE_KING)
        move_piece(pos, POS_WHITE_QS_ROOK, POS_WHITE_QS_CASTLE_ROOK, WHITE_ROOK);
    else if (move->to == POS_BLACK_KS_CASTLE_KING)
        move_piece(pos, POS_BLACK_KS_ROOK, POS_BLACK_KS_CASTLE_ROOK, BLACK_ROOK);
    else if (move->to == POS_BLACK_QS_CASTLE_KING)
        move_piece(pos, POS_BLACK_QS_ROOK, POS_BLACK_QS_CASTLE_ROOK, BLACK_ROOK);
}

static void update_en_passant_target(position_t *pos, move_t *move) {
    // Убираем старую цель взятия на проходе
    pos->flags.ep_target = SQUARE_NONE;

    // Создаем цель при двойном ходе
    if (abs(get_rank(move->from) - get_rank(move->to)) == 2 && move->piece == WHITE_PAWN) {
        pos->flags.ep_target = move->to - 1 * FILES;
    }
    else if (abs(get_rank(move->from) - get_rank(move->to)) == 2 && move->piece == BLACK_PAWN) {
        pos->flags.ep_target = move->to + 1 * FILES;
    }
}

static void en_passant(position_t *pos, move_t *move) 
{
    if (!move->en_passant) return;

    // Удаляем взятую на проходе пешку
    if (move->piece == WHITE_PAWN) {
        pos->pieces[BLACK_PAWN] &= ~(1ULL << (move->to + 1 * FILES));
    }
    else if (move->piece == BLACK_PAWN) {
        pos->pieces[WHITE_PAWN] &= ~(1ULL << (move->to - 1 * FILES));
    }
}

static void promote(position_t *pos, move_t *move)
{
    if (move->promote_to == PIECE_NONE) return;

    if (get_rank(move->to) != RANK_WHITE_PROMOTION && is_white_move(pos)) return;
    if (get_rank(move->to) != RANK_BLACK_PROMOTION && !is_white_move(pos)) return;

    // заменяем на повышенную фигуру
    pos->pieces[move->piece] &= ~(1ULL < move->to);
    pos->pieces[move->promote_to] |= 1ULL < move->to;
}

static void ply_count(position_t *pos, move_t *move)
{
    pos->flags.halfmoves++;
    // Пешка
    if (move->piece == WHITE_PAWN || move->piece == BLACK_PAWN) pos->flags.halfmoves = 0;
    // Взятие
    if (move->capture != PIECE_NONE || move->en_passant) pos->flags.halfmoves = 0;
}

void make_move(position_t *pos, move_t *move)
{
    // Хеш
    zobrist_update(pos, move);

    // Передвинуть фигуру
    move_piece(pos, move->from, move->to, move->piece);

    // Рокировка
    castle(pos, move);
    update_castle_rights(pos, move);

    // Взятие на проходе
    en_passant(pos, move);
    update_en_passant_target(pos, move);

    // Проведение пешки
    promote(pos, move);

    // Обновить счетчик полуходов
    ply_count(pos, move);
    
    // Чередование игрока
    pos->flags.side_to_move = opposite(pos->flags.side_to_move);
}

static void uncastle(position_t *pos, move_t *move) {
    if (move->castle) {
        if (move->to == POS_WHITE_KS_CASTLE_KING) { 
            unmove_piece(pos, POS_WHITE_KS_ROOK, POS_WHITE_KS_CASTLE_ROOK, WHITE_ROOK, PIECE_NONE);
        }
        if (move->to == POS_WHITE_QS_CASTLE_KING) {
            unmove_piece(pos, POS_WHITE_QS_ROOK, POS_WHITE_QS_CASTLE_ROOK, WHITE_ROOK, PIECE_NONE);
        }
        if (move->to == POS_BLACK_KS_CASTLE_KING) {
            unmove_piece(pos, POS_BLACK_KS_ROOK, POS_BLACK_KS_CASTLE_ROOK, BLACK_ROOK, PIECE_NONE);
        }
        if (move->to == POS_BLACK_QS_CASTLE_KING) {
            unmove_piece(pos, POS_BLACK_QS_ROOK, POS_BLACK_QS_CASTLE_ROOK, BLACK_ROOK, PIECE_NONE);
        }
    }
}

static void unen_passant(position_t *pos, move_t *move) 
{
    if (!move->en_passant) return;

    int dir = is_white(move->piece) ? 1 : -1;
    square_t target = move->to - 1 * FILES * dir;

    set_piece(pos, is_white(move->piece) ? BLACK_PAWN : WHITE_PAWN, target);
}

void unmake_move(position_t *pos, flags_t old_flags, move_t *move) 
{
    unmove_piece(pos, move->from, move->to, move->piece, move->capture);
    uncastle(pos, move);
    unen_passant(pos, move);
    pos->flags = old_flags;
    position_hash_pop(pos);
}

void make_null_move(position_t *pos) {
    // Хеш
    zobrist_null_update(pos);
    // Убираем старую цель взятия на проходе
    pos->flags.ep_target = SQUARE_NONE;
    // Обновить счетчик полуходов
    pos->flags.halfmoves++;
    // Чередование игрока
    pos->flags.side_to_move = opposite(pos->flags.side_to_move);
}

void unmake_null_move(position_t *pos, flags_t old_flags) {
    pos->flags = old_flags;
    position_hash_pop(pos);
}