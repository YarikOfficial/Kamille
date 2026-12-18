#pragma once

#include "position.h"
#include "move_generator.h"

#define ZOBRIST_SEED 0x9E3779B97F4A7C15ULL
#define CASTLING_VARIATIONS 16

typedef uint64_t zhash_t ;

// CORE
void zobrist_generate_keys();
zhash_t zobrist_compute(position_t *pos);
void zobrist_update(position_t *pos, move_t *move);
void zobrist_null_update(position_t *pos);