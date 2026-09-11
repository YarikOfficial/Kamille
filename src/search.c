#include "search.h"

#include "move_generator.h"
#include "make_move.h"
#include "evaluate.h"
#include "position.h"

#include <limits.h>

#include <stdio.h>

int negamax(position_t *pos, int depth) {
    move_t move_buffer[MOVE_BUFFER_LIMIT];
    int move_count = generate_moves(pos, move_buffer);

    if (move_count == 0) {
        if (is_king_in_check(pos, side_to_move(pos))) {
            return -(VALUE_MATE + depth);
        }
        else {
            return VALUE_STALEMATE;
        }
    }

    if (pos->flags.half_moves >= 100) {
        return VALUE_STALEMATE;
    }

    if (depth == 0) {
        return is_white_move(pos) ? evaluate(pos) : -evaluate(pos);
    }

    int max_score = INT_MIN;
    for (int i = 0; i < move_count; ++i) {
        move_t *move = &move_buffer[i];

        position_flags_t old_flags = pos->flags;
        make_move(pos, move);

        int score = -negamax(pos, depth - 1);

        unmake_move(pos, old_flags, move);

        if (score > max_score) max_score = score;
    }

    return max_score;
}

move_t search(position_t *pos, int depth) {
    printf("INITIAL POSITION:\n");
    print_position(pos);
    putchar('\n');

    // Создаем вектор для хранения ходов
    move_t moves[MOVE_BUFFER_LIMIT];
    int move_count = generate_moves(pos, moves);

    move_t best_move = {SQUARE_NONE, SQUARE_NONE};

    int max_score = INT_MIN;
    for (int i = 0; i < move_count; ++i) {
        move_t *move = &moves[i];

        position_flags_t old_flags = pos->flags;
        make_move(pos, move);

        int score = -negamax(pos, depth - 1);

        unmake_move(pos, old_flags, move);

        if (score > max_score) {
            max_score = score;
            best_move = *move;

            print_move_verbose(pos, &best_move, "MOVE: ");
            printf("Score: %d\n", score);
            putchar('\n');
        }
    }

    print_move_verbose(pos, &best_move, "BEST MOVE: ");
    putchar('\n');

    return best_move;
}