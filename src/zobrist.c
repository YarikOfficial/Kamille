#include "zobrist.h"
#include "position.h"

#include <stdint.h>
#include <stdlib.h>

static zhash_t zobrist_keys[RANKS * FILES][PIECE_COUNT];
static zhash_t zobrist_side[COLOR_COUNT];
static zhash_t zobrist_castling[CASTLING_VARIATIONS];
static zhash_t zobrist_en_passant[FILES];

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
    
    for (int b = 0; b < RANKS * FILES; ++b) {
    for (int p = 0; p < PIECE_COUNT; ++p) {
        zobrist_keys[b][p] = splitmix_rand();
    }}

    zobrist_side[0] = splitmix_rand();
    zobrist_side[1] = splitmix_rand();

    for (int c = 0; c < CASTLING_VARIATIONS; ++c) {
        zobrist_castling[c] = splitmix_rand();
    }

    for (int ep = 0; ep < FILES; ++ep) {
        zobrist_en_passant[ep] = splitmix_rand();
    }
}

zhash_t zobrist_compute(position_t *pos) {
    zhash_t hash = 0;

    // Фигуры
    for (int p = 0; p < PIECE_COUNT; ++p) {
        // hash ^= zobrist_keys[bit][p];
    }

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
    if (move->piece == WHITE_KING)
        new_castle &= ~(8 + 4);
    else if (move->piece == BLACK_KING)
        new_castle &= ~(2 + 1);

    // rook moved
    if (move->piece == WHITE_ROOK) {
        if (move->from.file == 0) new_castle &= ~8;
        if (move->from.file == 7) new_castle &= ~4;
    }
    if (move->piece == BLACK_ROOK) {
        if (move->from.file == 0) new_castle &= ~2;
        if (move->from.file == 7) new_castle &= ~1;
    }

    // rook captured
    if (move->capture == WHITE_ROOK) {
        if (move->to.rank == POS_WHITE_KS_ROOK.rank &&
            move->to.file == POS_WHITE_KS_ROOK.file)
            new_castle &= ~4;

        if (move->to.rank == POS_WHITE_QS_ROOK.rank &&
            move->to.file == POS_WHITE_QS_ROOK.file)
            new_castle &= ~8;
    }
    if (move->capture == BLACK_ROOK) {
        if (move->to.rank == POS_BLACK_KS_ROOK.rank &&
            move->to.file == POS_BLACK_KS_ROOK.file)
            new_castle &= ~1;

        if (move->to.rank == POS_BLACK_QS_ROOK.rank &&
            move->to.file == POS_BLACK_QS_ROOK.file)
            new_castle &= ~2;
    }

    return new_castle;
}

void zobrist_update_castle(position_t *pos, move_t *move, zhash_t *hash) {
    // Двигаем ладью
    if (move->castle) {
        if (match_square(move->to, POS_BLACK_KS_CASTLE_KING)) {
            *hash ^= zobrist_keys[bit(POS_BLACK_KS_ROOK)][BLACK_ROOK];
            *hash ^= zobrist_keys[bit(POS_BLACK_KS_CASTLE_ROOK)][BLACK_ROOK];
        }
        else if (match_square(move->to, POS_BLACK_QS_CASTLE_KING)) {
            *hash ^= zobrist_keys[bit(POS_BLACK_QS_ROOK)][BLACK_ROOK];
            *hash ^= zobrist_keys[bit(POS_BLACK_QS_CASTLE_ROOK)][BLACK_ROOK];
        }
        else if (match_square(move->to, POS_WHITE_KS_CASTLE_KING)) {
            *hash ^= zobrist_keys[bit(POS_WHITE_KS_ROOK)][WHITE_ROOK];
            *hash ^= zobrist_keys[bit(POS_WHITE_KS_CASTLE_ROOK)][WHITE_ROOK];
        }
        else if (match_square(move->to, POS_WHITE_QS_CASTLE_KING)) {
            *hash ^= zobrist_keys[bit(POS_WHITE_QS_ROOK)][WHITE_ROOK];
            *hash ^= zobrist_keys[bit(POS_WHITE_QS_CASTLE_ROOK)][WHITE_ROOK];
        }
    }

    // Обновляем права
    int old_castle = pos->flags.can_white_qs_castle * 8 +
                    pos->flags.can_white_ks_castle * 4 +
                    pos->flags.can_black_qs_castle * 2 +
                    pos->flags.can_black_ks_castle;
    int new_castle = calc_new_castle(move, old_castle);

    *hash ^= zobrist_castling[old_castle]; // delete
    *hash ^= zobrist_castling[new_castle]; // add
}

void zobrist_update_move(move_t *move, zhash_t *hash) {
    if (move->capture != PIECE_NONE) {
        *hash ^= zobrist_keys[bit(move->to)][move->capture]; // delete
    }

    // piece moved to
    piece_t piece = move->promote_to == PIECE_NONE ? move->piece : move->promote_to;
    *hash ^= zobrist_keys[bit(move->to)][piece];

    // piece moved from
    *hash ^= zobrist_keys[bit(move->from)][move->piece]; // delete
}

void zobrist_update_en_passant(position_t *pos, move_t *move, zhash_t *hash) {
    square_t ep = pos->flags.ep_target;

    if (!match_square(ep, SQUARE_NONE))
        *hash ^= zobrist_en_passant[ep.file]; // delete

    if ((move->piece == WHITE_PAWN || move->piece == BLACK_PAWN) 
            && abs(move->to.rank - move->from.rank) == 2)
        *hash ^= zobrist_en_passant[move->to.file]; // add


    if (move->en_passant) {
        int rank = move->to.rank + (is_white(move->piece) ? -1 : 1);
        square_t target = (square_t){rank, move->to.file};

        piece_t captured = get_piece(pos, target);

        *hash ^= zobrist_keys[bit(target)][captured];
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