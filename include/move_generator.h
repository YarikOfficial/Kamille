#pragma once
#include "make_move.h"
#include "position.h"

move_vector_t* generate_moves(position_t *pos);

int check_move(move_t* move);