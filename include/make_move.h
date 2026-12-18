#pragma once

#include <stdint.h>

#include "position.h"
#include "move_generator.h"

#define MOVE_NONE ((move_t){SQUARE_NONE, SQUARE_NONE, PIECE_NONE, PIECE_NONE, PIECE_NONE, false, false})

// CORE
void make_move(position_t *pos, move_t *move);
void unmake_move(position_t *pos, flags_t old_flags, move_t *move);
void make_null_move(position_t *pos);
void unmake_null_move(position_t *pos, flags_t old_flags);