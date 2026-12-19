#include <stdlib.h>

#include "make_move.h"
#include "move_generator.h"
#include "position.h"
#include "zobrist.h"

static void move_piece(position_t *pos, square_t from, square_t to, piece_t piece, piece_t capture) {
    piece_set(pos, piece, to);
    piece_reset(pos, piece, from);
    if (capture != PIECE_NONE) piece_reset(pos, capture, to);
}

static void unmove_piece(position_t *pos, square_t from, square_t to, piece_t piece, piece_t capture) {
    piece_set(pos, piece, from);
    piece_reset(pos, piece, to);
    if (capture != PIECE_NONE) piece_set(pos, capture, to);
}

static void update_castle_rights(position_t *pos, move_t *move) {
    // Отменяем право рокировки, если король сдвинулся
    if (move->piece == WHITE_KING) {
        pos->flags.can_white_ks_castle = 0;
        pos->flags.can_white_qs_castle = 0;
    }
    else if (move->piece == BLACK_KING) {
        pos->flags.can_black_ks_castle = 0;
        pos->flags.can_black_qs_castle = 0;
    }

    // Отменяем право рокировки если ладья сдвинулась
    if (move->from == POS_WHITE_QS_ROOK)
        pos->flags.can_white_qs_castle = 0;
    else if (move->from == POS_WHITE_KS_ROOK)
        pos->flags.can_white_ks_castle = 0;
    else if (move->from == POS_BLACK_QS_ROOK)
        pos->flags.can_black_qs_castle = 0;
    else if (move->from == POS_BLACK_KS_ROOK)
        pos->flags.can_black_ks_castle = 0;

    // Отменяем право рокировки, если ладью съели
    if (move->to == POS_WHITE_KS_ROOK)
        pos->flags.can_white_ks_castle = false;
    else if (move->to == POS_WHITE_QS_ROOK)
        pos->flags.can_white_qs_castle = false;
    else if (move->to == POS_BLACK_KS_ROOK)
        pos->flags.can_black_ks_castle = false;
    else if (move->to == POS_BLACK_QS_ROOK)
        pos->flags.can_black_qs_castle = false;
}

static void castle(position_t *pos, move_t *move) 
{
    if (!move->castle) return;
    if (move->piece != WHITE_KING && move->piece != BLACK_KING) return;

    // Двигаем ладью
    if (move->to == POS_WHITE_KS_CASTLE_KING)
        move_piece(pos, POS_WHITE_KS_ROOK, POS_WHITE_KS_CASTLE_ROOK, WHITE_ROOK, PIECE_NONE);
    else if (move->to == POS_WHITE_QS_CASTLE_KING)
        move_piece(pos, POS_WHITE_QS_ROOK, POS_WHITE_QS_CASTLE_ROOK, WHITE_ROOK, PIECE_NONE);
    else if (move->to == POS_BLACK_KS_CASTLE_KING)
        move_piece(pos, POS_BLACK_KS_ROOK, POS_BLACK_KS_CASTLE_ROOK, BLACK_ROOK, PIECE_NONE);
    else if (move->to == POS_BLACK_QS_CASTLE_KING)
        move_piece(pos, POS_BLACK_QS_ROOK, POS_BLACK_QS_CASTLE_ROOK, BLACK_ROOK, PIECE_NONE);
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
        piece_reset(pos, BLACK_PAWN, move->to + SOUTH);
    }
    else if (move->piece == BLACK_PAWN) {
        piece_reset(pos, WHITE_PAWN, move->to + NORTH);
    }
}

static void promote(position_t *pos, move_t *move)
{
    if (move->promote_to == PIECE_NONE) return;

    // заменяем на повышенную фигуру
    piece_reset(pos, move->piece, move->to);
    piece_set(pos, move->promote_to, move->to);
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
    assert(move->en_passant == ((move->to == pos->flags.ep_target) && (type(move->piece) == PAWN)));
    assert((get_rank(move->to) == RANK_8 && move->piece == WHITE_PAWN) == (move->promote_to != PIECE_NONE)
        || (get_rank(move->to) == RANK_1 && move->piece == BLACK_PAWN) == (move->promote_to != PIECE_NONE));
    assert(type(move->capture) != KING);
    assert(is_square_valid(move->from));
    assert(is_square_valid(move->to));

    // Хеш
    zobrist_update(pos, move);

    // Передвинуть фигуру
    move_piece(pos, move->from, move->to, move->piece, move->capture);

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

    int dir = is_white(move->piece) ? SOUTH : NORTH;
    square_t target = move->to + dir;

    piece_set(pos, is_white(move->piece) ? BLACK_PAWN : WHITE_PAWN, target);
}

static void unpromote(position_t *pos, move_t *move) {
    if (move->promote_to == PIECE_NONE) return;

    piece_reset(pos, move->promote_to, move->to);
}

void unmake_move(position_t *pos, flags_t old_flags, move_t *move) 
{
    unmove_piece(pos, move->from, move->to, move->piece, move->capture);
    uncastle(pos, move);
    unen_passant(pos, move);
    unpromote(pos, move);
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