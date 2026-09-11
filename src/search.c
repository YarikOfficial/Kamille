#include "search.h"

#include "move_generator.h"
#include "make_move.h"
#include "evaluate.h"
#include "position.h"

#include <limits.h>

#include <stdio.h>

int negamax(position_t *pos, int depth) {
    if (depth == 0) return evaluate(pos) * (is_white_move(pos) ? 1 : -1);

    move_vector_t *moves = generate_moves(pos);
    int max = INT_MIN;

    for (int i = 0; i < moves->size; ++i) {
        move_t *move = &moves->array[i];

        position_flags_t old_flags = pos->flags;
        make_move(pos, move);

        int score = -negamax(pos, depth - 1);

        unmake_move(pos, old_flags, move);

        if (score > max) max = score;
    }

    move_vector_free(moves);

    return max;
}

move_t search(position_t *pos, int depth) {
    move_vector_t *moves = generate_moves(pos);
    move_t best_move = {SQUARE_NONE, SQUARE_NONE};
    int max = INT_MIN;

    printf("INITIAL POSITION:\n");
    print_position(pos);
    putchar('\n');

    for (int i = 0; i < moves->size; ++i) {
        move_t *move = &moves->array[i];

        position_flags_t old_flags = pos->flags;
        make_move(pos, move);

        int score = -negamax(pos, depth - 1);

        unmake_move(pos, old_flags, move);

        if (score > max) {
            max = score;
            best_move = *move;

            print_move_verbose(pos, &best_move, "MOVE: ");
            printf("Score: %d\n", score);
            putchar('\n');
        }
    }

    print_move_verbose(pos, &best_move, "BEST MOVE: ");
    putchar('\n');

    move_vector_free(moves);

    return best_move;
}