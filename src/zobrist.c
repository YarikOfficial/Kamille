#include "zobrist.h"
#include "position.h"

#include <time.h>
#include <stdint.h>

static uint64_t zobrist_keys[BOARD_RANK_COUNT][BOARD_FILE_COUNT][COLOR_COUNT][PIECE_SIDE_COUNT];
static uint64_t zobrist_side[COLOR_COUNT];
static uint64_t zobrist_castling[4];
static uint64_t zobrist_en_passant[1];

static uint64_t xorshift64_state;

void xorshift64_srand(uint64_t seed) {
    xorshift64_state = (seed == 0) ? 5489ULL : seed;
}

uint64_t xorshift64_rand() {
    uint64_t x = xorshift64_state;
    x ^= x << 13;
    x ^= x >> 7;
    x ^= x << 17;
    return xorshift64_state = x;
}

void zobrist_generate_keys() {
    xorshift64_srand((uint64_t)time(NULL));
    
    for (int r = 0; r < BOARD_RANK_COUNT; ++r) 
    for (int f = 0; f < BOARD_FILE_COUNT; ++f) 
    for (int s = 0; s < COLOR_COUNT; ++s) 
    for (int p = 0; p < PIECE_SIDE_COUNT; ++p) 
        zobrist_keys[r][f][s][p] = xorshift64_rand();
}

void zobrist_generate_hash() {
    
}