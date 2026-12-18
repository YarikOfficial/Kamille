#include "move_generator.h"
#include "make_move.h"
#include "position.h"
#include "profile.h"
#include "engine.h"

#include <stdint.h>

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

int generate_piece(position_t *pos, move_t *moves, piece_t piece) {
    bb_t bb = pos->pieces[piece];

    size_t count = 0;
    while (bb) {
        square_t from = bb_pop(&bb);
        bb_t valid_moves = engine.attacks[type(piece)][from];

        while (valid_moves) {
            square_t to = bb_pop(&valid_moves);
            move_t move = {
                from, to,
                piece, get_piece(pos, to), 
                PIECE_NONE, false, false
            };
            moves[count++] = move;
        }
    }

    return count;
}

int generate_all(position_t *pos, move_t *moves) {
    int move_count = 0;

    piece_t from = is_white_move(pos) ? WHITE_PAWN : BLACK_PAWN;
    piece_t to = is_white_move(pos) ? WHITE_KING : BLACK_KING;
    for (piece_t p = from; p <= to; ++p) {
        move_count += generate_piece(pos, moves + move_count, p);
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