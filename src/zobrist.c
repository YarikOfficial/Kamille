#include "zobrist.h"
#include "position.h"

#include <stdint.h>

static zhash_t zobrist_keys[BOARD_RANKS][BOARD_FILES][COLOR_COUNT][PIECE_COUNT];
static zhash_t zobrist_side[COLOR_COUNT];
static zhash_t zobrist_castling[CASTLING_VARIATIONS];
static zhash_t zobrist_en_passant[BOARD_FILES];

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

static int color_index(piece_t piece) {
    return is_white(piece) ? 1 : 0;
}

void zobrist_generate_keys() {
    splitmix_srand(ZOBRIST_SEED);
    
    for (int r = 0; r < BOARD_RANKS; ++r) {
    for (int f = 0; f < BOARD_FILES; ++f) {
    for (int s = 0; s < COLOR_COUNT; ++s) {
    for (int p = 0; p < PIECE_COUNT; ++p) {
        zobrist_keys[r][f][s][p] = splitmix_rand();
    }}}}

    zobrist_side[0] = splitmix_rand();
    zobrist_side[1] = splitmix_rand();

    for (int c = 0; c < CASTLING_VARIATIONS; ++c) {
        zobrist_castling[c] = splitmix_rand();
    }

    for (int ep = 0; ep < BOARD_FILES; ++ep) {
        zobrist_en_passant[ep] = splitmix_rand();
    }
}

zhash_t zobrist_compute(position_t *pos) {
    zhash_t hash = 0;

    // Фигуры
    for (int r = 0; r < BOARD_RANKS; ++r) {
    for (int f = 0; f < BOARD_FILES; ++f) {
        piece_t p = get_piece(pos, (square_t){r,f});
        if (match_piece(p, PIECE_NONE)) continue;

        hash ^= zobrist_keys[r][f][color_index(p)][type(p)];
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
    square_t ep = pos->flags.ep_target;
    if (!match_square(ep, SQUARE_NONE))
        hash ^= zobrist_en_passant[ep.file];

    return hash;
}

int calc_new_castle(move_t *move, int old_castle){
    int new_castle = old_castle;

    // king moved
    if (match_piece(move->piece, PIECE_KING)) {
        if (is_white(move->piece))
            new_castle &= ~(8 + 4);
        else
            new_castle &= ~(2 + 1);
    }

    // rook moved
    if (match_piece(move->piece, PIECE_ROOK)) {
        if (move->from.rank == 0) {
            if (move->from.file == 0) new_castle &= ~8;
            if (move->from.file == 7) new_castle &= ~4;
        }
        if (move->from.rank == 7) {
            if (move->from.file == 0) new_castle &= ~2;
            if (move->from.file == 7) new_castle &= ~1;
        }
    }

    // rook captured
    if (match_piece(move->capture, PIECE_ROOK)) {
        if (is_white(move->capture)) {
            if (move->to.rank == WHITE_KS_ROOK.rank &&
                move->to.file == WHITE_KS_ROOK.file)
                new_castle &= ~4;

            if (move->to.rank == WHITE_QS_ROOK.rank &&
                move->to.file == WHITE_QS_ROOK.file)
                new_castle &= ~8;
        } else {
            if (move->to.rank == BLACK_KS_ROOK.rank &&
                move->to.file == BLACK_KS_ROOK.file)
                new_castle &= ~1;

            if (move->to.rank == BLACK_QS_ROOK.rank &&
                move->to.file == BLACK_QS_ROOK.file)
                new_castle &= ~2;
        }
    }

    return new_castle;
}

void zobrist_update_castle(position_t *pos, move_t *move, zhash_t *hash) {
    if (move->castle) {
        int rank = move->from.rank;

        int rook_from = move->to.file > move->from.file ? 7 : 0;
        int rook_to   = move->to.file > move->from.file ? 5 : 3;

        *hash ^= zobrist_keys[rank][rook_from]
                            [color_index(move->piece)][type(PIECE_ROOK)];

        *hash ^= zobrist_keys[rank][rook_to]
                            [color_index(move->piece)][type(PIECE_ROOK)];
    }

    int old_castle = pos->flags.can_white_qs_castle * 8 +
                    pos->flags.can_white_ks_castle * 4 +
                    pos->flags.can_black_qs_castle * 2 +
                    pos->flags.can_black_ks_castle;
    int new_castle = calc_new_castle(move, old_castle);

    *hash ^= zobrist_castling[old_castle]; // delete
    *hash ^= zobrist_castling[new_castle]; // add
}

void zobrist_update_move(move_t *move, zhash_t *hash) {
    if (!match_piece(move->capture, PIECE_NONE)) {
        *hash ^= zobrist_keys[move->to.rank][move->to.file]
                            [color_index(move->capture)][type(move->capture)]; // delete
    }

    // piece moved to
    piece_t piece = match_piece(move->promote_to, PIECE_NONE)
                    ? move->piece
                    : move->promote_to;
    *hash ^= zobrist_keys[move->to.rank][move->to.file]
                            [color_index(move->piece)][type(piece)];

    // piece moved from
    *hash ^= zobrist_keys[move->from.rank][move->from.file]
                        [color_index(move->piece)][type(move->piece)]; // delete
}

void zobrist_update_en_passant(position_t *pos, move_t *move, zhash_t *hash) {
    square_t ep = pos->flags.ep_target;

    if (!match_square(ep, SQUARE_NONE))
        *hash ^= zobrist_en_passant[ep.file]; // delete

    if (match_piece(move->piece, PIECE_PAWN) &&
            abs(move->to.rank - move->from.rank) == 2)
        *hash ^= zobrist_en_passant[move->to.file]; // add


    if (move->en_passant) {
        int rank = move->to.rank + (color(move->piece) == COLOR_WHITE ? -1 : 1);

        piece_t captured = PIECE_PAWN * -color(move->piece);

        *hash ^= zobrist_keys[rank][move->to.file]
                             [color_index(captured)][type(captured)];
    }
}

void zobrist_update(position_t *pos, move_t *move) {
    zhash_t hash = position_hash_peek(pos);

    // piece captured
    zobrist_update_move(move, &hash);

    // change side
    hash ^= zobrist_side[is_white_move(pos)];   // delete
    hash ^= zobrist_side[!is_white_move(pos)];  // add

    // en-passant
    zobrist_update_en_passant(pos, move, &hash);

    // castle
    zobrist_update_castle(pos, move, &hash);
    
    position_hash_push(pos, hash);
}

void zobrist_null_update(position_t *pos) {
    zhash_t hash = position_hash_peek(pos);

    // remove en-passant
    hash ^= zobrist_en_passant[pos->flags.ep_target.file]; // delete

    // change side
    hash ^= zobrist_side[is_white_move(pos)];   // delete
    hash ^= zobrist_side[!is_white_move(pos)];  // add

    position_hash_push(pos, hash);
}