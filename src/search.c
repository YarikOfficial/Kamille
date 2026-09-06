#include "search.h"

#include "move_generator.h"
#include "make_move.h"

void search_step(position_t *pos) {
    move_vector_t *moves = generate_moves();

    for (int i = 0; i < moves->count; ++i) {
        move_t *move = &moves.array[i];
        make_move(pos, move);
    }
}

void negamax(position_t *pos, int depth) {
    if (depth == 0) evaluate(pos);
}