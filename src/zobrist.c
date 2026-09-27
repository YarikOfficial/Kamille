#include "zobrist.h"
#include "position.h"
#include "make_move.h"

#include <stdint.h>

static zhash_t zobrist_keys[BOARD_RANK_COUNT][BOARD_FILE_COUNT][COLOR_COUNT][PIECE_COUNT];
static zhash_t zobrist_side[COLOR_COUNT];
static zhash_t zobrist_castling[CASTLING_VARIATIONS];
static zhash_t zobrist_en_passant[BOARD_FILE_COUNT];

static zhash_t splitmix_state;

void splitmix_srand(zhash_t seed) {
    splitmix_state = (seed == 0) ? 5489ULL : seed;
}

zhash_t splitmix_rand() {
    splitmix_state += 0x9e3779b97f4a7c15;

    zhash_t z = splitmix_state;
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9;
    z = (z ^ (z >> 27)) * 0x94d049bb133111eb;
    return z ^ (z >> 31);
}

void zobrist_generate_keys() {
    splitmix_srand(ZOBRIST_SEED);
    
    for (int r = 0; r < BOARD_RANK_COUNT; ++r) {
    for (int f = 0; f < BOARD_FILE_COUNT; ++f) {
    for (int s = 0; s < COLOR_COUNT; ++s) {
    for (int p = 0; p < PIECE_COUNT; ++p) {
        zobrist_keys[r][f][s][p] = splitmix_rand();
    }}}}

    zobrist_side[0] = splitmix_rand();
    zobrist_side[1] = splitmix_rand();

    for (int c = 0; c < CASTLING_VARIATIONS; ++c) {
        zobrist_castling[c] = splitmix_rand();
    }

    for (int ep = 0; ep < BOARD_FILE_COUNT; ++ep) {
        zobrist_en_passant[ep] = splitmix_rand();
    }
}

zhash_t zobrist_compute(position_t *pos) {
    zhash_t hash = 0;

    // Фигуры
    for (int r = 0; r < BOARD_RANK_COUNT; ++r) {
    for (int f = 0; f < BOARD_FILE_COUNT; ++f) {
        piece_t p = get_piece(pos, (square_t){r,f});
        if (match_piece(p, PIECE_NONE)) continue;

        hash ^= zobrist_keys[r][f][color(p)][type(p)];
    }}

    // Сторона
    hash ^= zobrist_side[is_white_move(pos)];

    // Рокировки
    int castle_var = pos->flags.can_white_qs_castle * 8 +
                     pos->flags.can_white_ks_castle * 4 +
                     pos->flags.can_black_qs_castle * 2 +
                     pos->flags.can_black_ks_castle;
    hash ^= zobrist_castling[castle_var];

    // Эн пассант
    square_t ep = pos->flags.en_passant_target;
    if (!match_square(ep, SQUARE_NONE))
        hash ^= zobrist_en_passant[ep.file];

    return hash;
}

void zobrist_update(position_t *pos, move_t *move) {
    // pos->hash ^= zobrist_keys[move->to.rank][move->to.file][color(move->capture)][type(move->capture)];
    // pos->hash ^= zobrist_keys[move->to.rank][move->to.file][color(move->piece)][type(move->piece)];
    // pos->hash ^= zobrist_keys[move->from.rank][move->from.file][color(move->piece)][type(move->piece)];
    // move->castle;
    // move->promote_to;
    // move->en_passant;
}