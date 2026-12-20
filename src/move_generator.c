#include "move_generator.h"
#include "chess_types.h"
#include "make_move.h"
#include "position.h"
#include "profile.h"
#include "engine.h"
#include "bitboard.h"

#include <stdint.h>
#include <stdio.h>

extern engine_t engine;

bool is_castle_attacked(position_t *pos, color_t side, move_t *move) {
    if (!move->castle) return false;

    // Замок под атакой?
    bool attacked = false;
    if (move->to == SQ_G1) attacked = is_square_attacked(pos, SQ_E1, opposite(side))
                                   || is_square_attacked(pos, SQ_F1, opposite(side))
                                   || is_square_attacked(pos, SQ_G1, opposite(side));
    if (move->to == SQ_C1) attacked = is_square_attacked(pos, SQ_E1, opposite(side))
                                   || is_square_attacked(pos, SQ_D1, opposite(side))
                                   || is_square_attacked(pos, SQ_C1, opposite(side));
    if (move->to == SQ_G8) attacked = is_square_attacked(pos, SQ_E8, opposite(side))
                                   || is_square_attacked(pos, SQ_F8, opposite(side))
                                   || is_square_attacked(pos, SQ_G8, opposite(side));
    if (move->to == SQ_C8) attacked = is_square_attacked(pos, SQ_E8, opposite(side))
                                   || is_square_attacked(pos, SQ_D8, opposite(side))
                                   || is_square_attacked(pos, SQ_C8, opposite(side));

    return attacked;
}

static bool is_move_legal(position_t *pos, move_t *move) {
    color_t side = side_to_move(pos);
    flags_t old_flags = pos->flags;

    if (is_castle_attacked(pos, side, move)) return false;

    make_move(pos, move);
    PSTART(14, "King 'Check' Check");
    bool legal = !is_king_in_check(pos, side);
    PEND(14);
    unmake_move(pos, old_flags, move);

    return legal;
}

static int generate_promotes(move_t *moves, color_t us, 
    square_t from, square_t to, piece_t piece, piece_t capture) 
{
    size_t count = 0;
    for (piecetype_t piecetype = KNIGHT; piecetype <= QUEEN; ++piecetype) {
        move_t move = {
            .from=from, .to=to,
            .piece=piece, .capture=capture,
            .promote_to=to_piece(piecetype, us), .castle=false, .en_passant=false
        };
        moves[count++] = move;
    }

    return count;
}

static int generate_pawn_moves(position_t *pos, move_t *moves, color_t us) {
    const piece_t piece = to_piece(PAWN, us);
    bb_t bb = get_piece_bb(pos, PAWN, us);

    const bb_t friends = pos->occupancy[color(piece)];
    const bb_t enemies = pos->occupancy[opposite(color(piece))];
    const bb_t everyone = friends | enemies;

    const direction_t dir      = us == WHITE ? NORTH  : SOUTH;
    const uint8_t start_rank   = us == WHITE ? RANK_2 : RANK_7;
    const uint8_t promote_rank = us == WHITE ? RANK_8 : RANK_1;

    size_t count = 0;
    while (bb) {
        square_t from = bb_pop(&bb);
        // Взятия
        bb_t captures = enemies;
        if (is_square_valid(pos->flags.ep_target)) 
            captures |= bb_square(pos->flags.ep_target);
        bb_t moves_valid = bb_attacks_pawn(from, color(piece)) & captures;
        // Обычный ход
        bb_t move_one = bb_square(from + dir) & ~everyone;
        moves_valid |= move_one;
        // Двойной ход
        if ((get_rank(from) == start_rank) && move_one) {
            bb_t move_double = bb_square(from + 2 * dir) & ~everyone;
            moves_valid |= move_double;
        }

        // Генерируем ходы
        while (moves_valid) {
            square_t to = bb_pop(&moves_valid);
            if (get_rank(to) == promote_rank) {
                count += generate_promotes(moves + count, us, from, to, piece, get_piece(pos, to));
            }
            else {
                bool is_ep = to == pos->flags.ep_target;
                move_t move = {
                    .from=from, .to=to,
                    .piece=piece, get_piece(pos, to),
                    .promote_to=PIECE_NONE, .castle=false, .en_passant=is_ep
                };
                moves[count++] = move;
            }
        }
    }

    return count;
}

static int generate_piece_moves(position_t *pos, move_t *moves, piecetype_t piecetype, color_t us) {
    assert(piecetype != PAWN);

    bb_t bb = get_piece_bb(pos, piecetype, us);
    const bb_t friends = pos->occupancy[us];
    const bb_t enemies = pos->occupancy[opposite(us)];
    const bb_t everyone = friends | enemies;

    size_t count = 0;
    while (bb) {
        const square_t from = bb_pop(&bb);
        bb_t moves_all = bb_attacks(piecetype, from, everyone);
        // Запрещаем взятия друзей
        bb_t moves_valid = moves_all & ~friends;
        
        // Рокировка
        if (piecetype == KING) {
            if (us == BLACK) {
                if (pos->flags.can_black_ks_castle && (everyone & BB_PATH_BLACK_OO) == 0)
                    moves_valid |= bb_square(SQ_G8);
                if (pos->flags.can_black_qs_castle && (everyone & BB_PATH_BLACK_OOO) == 0)
                    moves_valid |= bb_square(SQ_C8);
            } else {
                if (pos->flags.can_white_ks_castle && (everyone & BB_PATH_WHITE_OO) == 0)
                    moves_valid |= bb_square(SQ_G1);
                if (pos->flags.can_white_qs_castle && (everyone & BB_PATH_WHITE_OOO) == 0)
                    moves_valid |= bb_square(SQ_C1);
            }
        }

        // Генерируем ходы
        while (moves_valid) {
            const square_t to = bb_pop(&moves_valid);

            const bool castle = piecetype == KING && dist_file(from, to) >= 2;
            move_t move = {
                .from=from, .to=to,
                .piece=to_piece(piecetype, us), get_piece(pos, to),
                .promote_to=PIECE_NONE, .castle=castle, .en_passant=false
            };
            moves[count++] = move;
        }
    }

    return count;
}

int generate_pseudo(position_t *pos, move_t *moves) {
    int move_count = 0;

    color_t us = side_to_move(pos);
    move_count += generate_pawn_moves(pos, moves, us);

    for (piecetype_t piecetype = KNIGHT; piecetype <= KING; ++piecetype) {
        move_count += generate_piece_moves(pos, moves + move_count, piecetype, us);
    }

    return move_count;
}

int generate_legal(position_t *pos, move_t *moves) {
    move_t all[MOVES_MAX];
    int n = generate_pseudo(pos, all);

    int move_count = 0;
    for (int i = 0; i < n; ++i)
    {
        move_t *move = &all[i];

        PSTART(12, "LEG - Legal Check");
        if (is_move_legal(pos, move))
            moves[move_count++] = *move;
        PEND(12);
    }
    
    return move_count;
}

static int generate_noisy_pawn_moves(position_t *pos, move_t *moves, color_t us) {
    const piece_t piece = to_piece(PAWN, us);
    bb_t bb = get_piece_bb(pos, PAWN, us);

    const bb_t friends = pos->occupancy[color(piece)];
    const bb_t enemies = pos->occupancy[opposite(color(piece))];
    const bb_t everyone = friends | enemies;

    const direction_t dir      = us == WHITE ? NORTH  : SOUTH;
    const uint8_t promote_rank = us == WHITE ? RANK_8 : RANK_1;

    size_t count = 0;
    while (bb) {
        square_t from = bb_pop(&bb);
        // Взятия
        bb_t captures = enemies;
        if (is_square_valid(pos->flags.ep_target)) 
            captures |= bb_square(pos->flags.ep_target);
        bb_t moves_valid = bb_attacks_pawn(from, color(piece)) & captures;
        // Ходы до повышения
        bb_t move_one = bb_square(from + dir) & ~everyone;
        moves_valid |= move_one & bb_rank(promote_rank);

        // Генерируем ходы
        while (moves_valid) {
            square_t to = bb_pop(&moves_valid);
            if (get_rank(to) == promote_rank) {
                count += generate_promotes(moves + count, us, from, to, piece, get_piece(pos, to));
            }
            else {
                bool is_ep = to == pos->flags.ep_target;
                move_t move = {
                    .from=from, .to=to,
                    .piece=piece, get_piece(pos, to),
                    .promote_to=PIECE_NONE, .castle=false, .en_passant=is_ep
                };
                moves[count++] = move;
            }
        }
    }

    return count;
}

// NOISY
static int generate_noisy_piece_moves(position_t *pos, move_t *moves, piecetype_t piecetype, color_t us) {
    assert(piecetype != PAWN);

    bb_t bb = get_piece_bb(pos, piecetype, us);
    const bb_t friends = pos->occupancy[us];
    const bb_t enemies = pos->occupancy[opposite(us)];
    const bb_t everyone = friends | enemies;

    size_t count = 0;
    while (bb) {
        const square_t from = bb_pop(&bb);
        bb_t moves_all = bb_attacks(piecetype, from, everyone);
        // Разрешаем только взятия
        bb_t moves_valid = moves_all & enemies;

        // Генерируем ходы
        while (moves_valid) {
            const square_t to = bb_pop(&moves_valid);

            move_t move = {
                .from=from, .to=to,
                .piece=to_piece(piecetype, us), get_piece(pos, to),
                .promote_to=PIECE_NONE, .castle=false, .en_passant=false
            };
            moves[count++] = move;
        }
    }

    return count;
}

int generate_noisy_pseudo(position_t *pos, move_t *moves) {
    int move_count = 0;

    color_t us = side_to_move(pos);
    move_count += generate_noisy_pawn_moves(pos, moves, us);

    for (piecetype_t piecetype = KNIGHT; piecetype <= KING; ++piecetype) {
        move_count += generate_noisy_piece_moves(pos, moves + move_count, piecetype, us);
    }

    return move_count;
}

int generate_legal_noisy(position_t *pos, move_t *moves) {
    move_t all[MOVES_MAX];
    int n = generate_noisy_pseudo(pos, all);

    int move_count = 0;
    for (int i = 0; i < n; ++i)
    {
        move_t *move = &all[i];

        PSTART(12, "LEG - Legal Check");
        if (is_move_legal(pos, move))
            moves[move_count++] = *move;
        PEND(12);
    }

    return move_count;
}