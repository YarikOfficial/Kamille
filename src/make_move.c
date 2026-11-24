#include <stdlib.h>

#include "make_move.h"
#include "position.h"
#include "zobrist.h"

static void move_piece(position_t *pos, square_t from, square_t to, piece_t piece) {
    set_piece(pos, to, piece);
    set_piece(pos, from, PIECE_NONE);

    if (match_piece(piece, PIECE_KING))
        pos->kings[color(piece) == COLOR_WHITE] = to;
}

static void unmove_piece(position_t *pos, square_t from, square_t to, 
                         piece_t piece, piece_t capture) {
    set_piece(pos, to, capture);
    set_piece(pos, from, piece);

    if (match_piece(piece, PIECE_KING))
        pos->kings[color(piece) == COLOR_WHITE] = from;
}

static void update_castle_rights(position_t *pos, move_t *move) {
    // Отменяем право рокировки, если король или ладья
    if (is_white_move(pos))
    {
        if (match_piece(move->piece, PIECE_KING))
        {
            pos->flags.can_white_ks_castle = 0;
            pos->flags.can_white_qs_castle = 0;
        }
        else if (match_piece(move->piece, PIECE_ROOK) && match_square(move->from, WHITE_QS_ROOK))
            pos->flags.can_white_qs_castle = 0;
        else if (match_piece(move->piece, PIECE_ROOK) && match_square(move->from, WHITE_KS_ROOK))
            pos->flags.can_white_ks_castle = 0;
    }
    else
    {
        if (match_piece(move->piece, PIECE_KING))
        {
            pos->flags.can_black_ks_castle = 0;
            pos->flags.can_black_qs_castle = 0;
        }
        else if (match_piece(move->piece, PIECE_ROOK) && match_square(move->from, BLACK_QS_ROOK))
            pos->flags.can_black_qs_castle = 0;
        else if (match_piece(move->piece, PIECE_ROOK) && match_square(move->from, BLACK_KS_ROOK))
            pos->flags.can_black_ks_castle = 0;
    }

    // Отменяем право рокировки, если ладью съели
    if (match_piece(move->capture, PIECE_ROOK)) {
        if (match_square(move->to, WHITE_KS_ROOK))
            pos->flags.can_white_ks_castle = false;
        else if (match_square(move->to, WHITE_QS_ROOK))
            pos->flags.can_white_qs_castle = false;
        else if (match_square(move->to, BLACK_KS_ROOK))
            pos->flags.can_black_ks_castle = false;
        else if (match_square(move->to, BLACK_QS_ROOK))
            pos->flags.can_black_qs_castle = false;
    }
}

static void castle(position_t *pos, move_t *move) 
{
    if (!move->castle) return;
    if (!match_piece(move->piece, PIECE_KING)) return;

    // Двигаем ладью
    if (match_square(move->to, WHITE_KS_KING_CASTLE))
        move_piece(pos, WHITE_KS_ROOK, WHITE_KS_ROOK_CASTLE, get_piece(pos, WHITE_KS_ROOK));
    else if (match_square(move->to, WHITE_QS_KING_CASTLE))
        move_piece(pos, WHITE_QS_ROOK, WHITE_QS_ROOK_CASTLE, get_piece(pos, WHITE_QS_ROOK));
    else if (match_square(move->to, BLACK_KS_KING_CASTLE))
        move_piece(pos, BLACK_KS_ROOK, BLACK_KS_ROOK_CASTLE, get_piece(pos, BLACK_KS_ROOK));
    else if (match_square(move->to, BLACK_QS_KING_CASTLE))
        move_piece(pos, BLACK_QS_ROOK, BLACK_QS_ROOK_CASTLE, get_piece(pos, BLACK_QS_ROOK));
}

static void update_en_passant_target(position_t *pos, move_t *move) {
    // Убираем старую цель взятия на проходе
    pos->flags.en_passant_target.rank = -1;
    pos->flags.en_passant_target.file = -1;

    // Создаем цель при двойном ходе
    if (abs(move->from.rank - move->to.rank) == 2 &&
        match_piece(move->piece, PIECE_PAWN))
    {
        if (is_white_move(pos)) {
            pos->flags.en_passant_target.rank = move->to.rank - 1;
            pos->flags.en_passant_target.file = move->to.file;
        }
        else {
            pos->flags.en_passant_target.rank = move->to.rank + 1;
            pos->flags.en_passant_target.file = move->to.file;
        }
    }
}

static void en_passant(position_t *pos, move_t *move) 
{
    if (!move->en_passant) return;
    if (!match_piece(move->piece, PIECE_PAWN)) return;

    // Удаляем взятую на проходе пешку
    if (is_white_move(pos)) pos->board[move->to.rank - 1][move->to.file] = PIECE_NONE;
    else                    pos->board[move->to.rank + 1][move->to.file] = PIECE_NONE;
}

static void promote(position_t *pos, move_t *move)
{
    if (match_piece(move->promote_to, PIECE_NONE)) return;
    if (move->to.rank != WHITE_PAWN_PROMOTION_RANK && is_white_move(pos)) return;
    if (move->to.rank != BLACK_PAWN_PROMOTION_RANK && !is_white_move(pos)) return;

    pos->board[move->to.rank][move->to.file] = move->promote_to;
}

static void ply_count(position_t *pos, move_t *move)
{
    if (match_piece(move->piece, PIECE_PAWN)) pos->flags.half_moves = 0;
    if (!match_piece(move->capture, PIECE_NONE)) pos->flags.half_moves = 0;

    pos->flags.half_moves++;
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
    pos->flags.side_to_move = -pos->flags.side_to_move;

    // zhash_t incremental = position_hash_peek(pos);
    // zhash_t computed = zobrist_compute(pos);

    // if (incremental != computed) {
    //     fprintf(stderr, "ZOBRIST HASH MISS\n");
    //     fprintf(stderr, "Incremental: %llu\n",
    //             (unsigned long long)incremental);
    //     fprintf(stderr, "Computed:    %llu\n",
    //             (unsigned long long)computed);

    //     fprintf(stderr, "Move: %d,%d -> %d,%d\n",
    //             move->from.rank, move->from.file,
    //             move->to.rank, move->to.file);

    //     fprintf(stderr, "Piece: %d Capture: %d Promote: %d\n",
    //             move->piece, move->capture, move->promote_to);

    //     fprintf(stderr, "Castle: %d EP: %d\n",
    //             move->castle, move->en_passant);
    //     exit(1);
    // }
}

static void uncastle(position_t *pos, move_t *move) {
    if (move->castle) {
        if (match_square(move->to, WHITE_KS_KING_CASTLE)) {
            unmove_piece(pos, WHITE_KS_ROOK, WHITE_KS_ROOK_CASTLE, 
                         get_piece(pos, WHITE_KS_ROOK_CASTLE), PIECE_NONE);
        }
        if (match_square(move->to, WHITE_QS_KING_CASTLE)) {
            unmove_piece(pos, WHITE_QS_ROOK, WHITE_QS_ROOK_CASTLE, 
                         get_piece(pos, WHITE_QS_ROOK_CASTLE), PIECE_NONE);
        }
        if (match_square(move->to, BLACK_KS_KING_CASTLE)) {
            unmove_piece(pos, BLACK_KS_ROOK, BLACK_KS_ROOK_CASTLE, 
                         get_piece(pos, BLACK_KS_ROOK_CASTLE), PIECE_NONE);
        }
        if (match_square(move->to, BLACK_QS_KING_CASTLE)) {
            unmove_piece(pos, BLACK_QS_ROOK, BLACK_QS_ROOK_CASTLE, 
                         get_piece(pos, BLACK_QS_ROOK_CASTLE), PIECE_NONE);
        }
    }
}

static void unen_passant(position_t *pos, move_t *move) 
{
    if (!move->en_passant) return;

    square_t target = {
        .rank = move->to.rank - 1 * color(move->piece),
        .file = move->to.file
    };

    pos->board[target.rank][target.file] = PIECE_PAWN * opposite(color(move->piece));
}

void unmake_move(position_t *pos, position_flags_t old_flags, move_t *move) 
{
    unmove_piece(pos, move->from, move->to, move->piece, move->capture);
    uncastle(pos, move);
    unen_passant(pos, move);
    pos->flags = old_flags;
    position_hash_pop(pos);
}