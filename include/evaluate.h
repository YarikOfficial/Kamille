#pragma once

#include "position.h"

#include <limits.h>

#define VALUE_PAWN 100
#define VALUE_KNIGHT 300
#define VALUE_BISHOP 300
#define VALUE_ROOK 500
#define VALUE_QUEEN 900
#define VALUE_MATE 999999
#define VALUE_STALEMATE 0
#define VALUE_STOP INT_MAX

int evaluate(position_t *pos);