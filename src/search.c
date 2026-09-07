#include "search.h"

#include "move_generator.h"
#include "make_move.h"
#include "evaluate.h"

#include <limits.h>

#include <stdio.h>

int negamax(position_t *pos, int depth) {
    if (depth == 0) return -evaluate(pos);

    move_vector_t *moves = generate_moves(pos);
    int max = INT_MIN;

    for (int i = 0; i < moves->size; ++i) {
        move_t *move = &moves->array[i];

        position_flags_t old_flags = pos->flags;
        make_move(pos, move);

        int score = -negamax(pos, depth - 1);

        // if (abs(move->piece) == PIECE_QUEEN) {
        //     position_print(pos);
        //     printf("eval: %d\n", evaluate(pos));
        // }

        unmake_move(pos, old_flags, move);

        if (score > max) max = score;
    }

    move_vector_free(moves);

    return max;
}

move_t search(position_t *pos, int depth) {
    move_vector_t *moves = generate_moves(pos);
    move_t best_move;
    int max = INT_MIN;

    // position_print(pos);
    // printf("Eval: %d\n", evaluate(pos));

    for (int i = 0; i < moves->size; ++i) {
        move_t *move = &moves->array[i];

        position_flags_t old_flags = pos->flags;
        make_move(pos, move);

        int score = -negamax(pos, depth - 1);

        // position_print(pos);
        // printf("eval: %d\n", evaluate(pos));

        unmake_move(pos, old_flags, move);

        if (score > max) {
            max = score;
            best_move = *move;
        }
    }

    move_vector_free(moves);

    // make_move(pos, &best_move);

    // position_print(pos);
    // printf("Eval: %d\n", evaluate(pos));

    return best_move;
}