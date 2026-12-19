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

static bool is_castle_attacked(position_t *pos, color_t side, move_t *move) {
    if (!move->castle) return false;

    // Замок под атакой?

    return false;
}

static bool is_move_legal(position_t *pos, move_t *move) {
    color_t side = side_to_move(pos);
    flags_t old_flags = pos->flags;

    make_move(pos, move);
    bool legal = !is_king_in_check(pos, side) && !is_castle_attacked(pos, side, move);
    unmake_move(pos, old_flags, move);

    return legal;
}

static int generate_promotes(move_t *moves, bool is_white, 
    square_t from, square_t to, piece_t piece, piece_t capture) 
{
    size_t count = 0;
    piece_t start = is_white ? WHITE_KNIGHT : BLACK_KNIGHT;
    piece_t end = is_white ? WHITE_QUEEN : BLACK_QUEEN;
    for (piece_t p = start; p <= end; ++p) {
        move_t move = {
            from, to,
            piece, capture,
            p, false, false
        };
        moves[count++] = move;
    }

    return count;
}

static int generate_pawn_moves(position_t *pos, move_t *moves, bool is_white) {
    const piece_t piece = is_white ? WHITE_PAWN : BLACK_PAWN;

    bb_t bb = pos->pieces[piece];
    const bb_t friends = pos->occupancy[color(piece)];
    const bb_t enemies = pos->occupancy[opposite(color(piece))];
    const bb_t everyone = friends | enemies;

    const direction_t dir = is_white ? NORTH : SOUTH;
    const uint8_t start_rank = is_white ? RANK_2 : RANK_7;
    const uint8_t promote_rank = is_white ? RANK_8 : RANK_1;

    size_t count = 0;
    while (bb) {
        square_t from = bb_pop(&bb);
        bb_t moves_valid = attacks(piece, from) & enemies;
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
                count += generate_promotes(moves + count, is_white, from, to, piece, get_piece(pos, to));
            }
            else {
                if (get_rank(to) == RANK_1) printf("rank %d\n", get_rank(to));
                bool ep = to == pos->flags.ep_target;
                move_t move = {
                    from, to,
                    piece, get_piece(pos, to), 
                    PIECE_NONE, ep, false
                };
                moves[count++] = move;
            }
        }
    }

    return count;
}

static int generate_piece_moves(position_t *pos, move_t *moves, piece_t piece) {
    bb_t bb = pos->pieces[piece];
    bb_t friends = pos->occupancy[color(piece)];

    size_t count = 0;
    while (bb) {
        square_t from = bb_pop(&bb);
        bb_t moves_all = attacks(piece, from);
        bb_t moves_valid = moves_all & ~friends;

        // Генерируем ходы
        while (moves_valid) {
            square_t to = bb_pop(&moves_valid);

            bool castle = type(piece) == KING && dist_file(from, to) >= 2;
            move_t move = {
                from, to,
                piece, get_piece(pos, to), 
                PIECE_NONE, false, castle
            };
            moves[count++] = move;
        }
    }

    return count;
}

int generate_all(position_t *pos, move_t *moves) {
    int move_count = 0;

    move_count += generate_pawn_moves(pos, moves, is_white_move(pos));

    piece_t from = is_white_move(pos) ? WHITE_KNIGHT : BLACK_KNIGHT;
    piece_t to = is_white_move(pos) ? WHITE_KING : BLACK_KING;
    for (piece_t p = from; p <= to; ++p) {
        move_count += generate_piece_moves(pos, moves + move_count, p);
    }

    return move_count;
}

int generate_legal(position_t *pos, move_t *moves) {
    move_t all[MOVES_MAX];
    int n = generate_all(pos, all);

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

int generate_noisy(position_t *pos, move_t *moves) {
    move_t all[MOVES_MAX];
    int n = generate_all(pos, all);

    int move_count = 0;
    for (int i = 0; i < n; ++i)
    {
        move_t *move = &all[i];

        bool noisy = move->capture != PIECE_NONE
                  || move->promote_to != PIECE_NONE
                  || move->en_passant;

        // Если тихий ход
        if (!noisy) continue;

        if (is_move_legal(pos, move))
            moves[move_count++] = *move;
    }

    return move_count;
}