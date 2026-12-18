#include "move_generator.h"
#include "make_move.h"
#include "position.h"
#include "profile.h"

static bool is_king_in_check(position_t *pos, color_t side) {
    return false;
}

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

int generate_all(position_t *pos, move_t *moves) {
    int move_count = 0;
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

        bool noisy = !match_piece(move->capture, PIECE_NONE)
                  || move->en_passant
                  || !match_piece(move->promote_to, PIECE_NONE);

        // Если тихий ход
        if (!noisy) {
            continue;
        }

        if (is_move_legal(pos, move))
            moves[move_count++] = *move;
    }

    return move_count;
}