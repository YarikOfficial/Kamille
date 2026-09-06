#pragma once

#include "make_move.h"
#include "position.h"

#define MOVE_VEC_CAP 2

typedef struct move_vector_s {
    move_t *array;
    int size;
    int cap;
} move_vector_t;

move_vector_t* generate_moves(position_t *pos);

void move_vector_free(move_vector_t *mv);