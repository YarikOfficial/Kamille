#pragma once

#include "position.h"

#define VALUE_PAWN 100
#define VALUE_KNIGHT 300
#define VALUE_BISHOP 300
#define VALUE_ROOK 500
#define VALUE_QUEEN 900
#define VALUE_MATE 999999
#define VALUE_STALEMATE 0

int evaluate(position_t *pos);