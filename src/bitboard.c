#include "bitboard.h"
#include "chess_types.h"

#include <stdio.h>

bb_t raw_attacks_pieces[PIECETYPE_NB][SQUARE_NB];
bb_t raw_attacks_pawn[COLOR_NB][SQUARE_NB];

bb_t magic_attacks[SQUARE_NB * 2 * (1 << 12)];

magic_t rook_magics[SQUARE_NB];
magic_t bishop_magics[SQUARE_NB];

void bb_print(bb_t bb) {
    const char p = '1', dot = '.';
    
    for (int8_t r = RANKS - 1; r >= 0; --r) {
        for (int8_t f = 0; f < FILES; ++f) {
            putchar(bb & (1ULL << to_square(r, f)) ? p : dot);
        }
        putchar('\n');
    }
}

static uint64_t find_magic(bb_t raw_attacks) {
    return 0;
}

void magic_init() {
    bb_t *ptr = magic_attacks;
    for (square_t sq = SQ_A1; sq <= SQ_H8; ++sq) {
        magic_t *magic_entry = &rook_magics[sq];

        magic_entry->moves = magic_attacks;
        magic_entry->shift = 12;
        magic_entry->magic = find_magic(raw_attacks_pieces[ROOK][sq]);
        magic_entry->mask = 0;

        bb_t edges = ((BB_RANK_1 | BB_RANK_8) & ~bb_square_rank(sq))
                   | ((BB_FILE_A | BB_FILE_H) & ~bb_square_file(sq));
        
    }
}

static bb_t dumb7fill(direction_t dir, bb_t gen, bb_t pro) {
    bb_t flood = 0;
    while (gen) {
        gen = shift_dir(gen, dir) & pro;
        flood |= gen;
    }
    return flood;
}

void bb_on_empty_attacks_init() {
    // Атаки на пустой доске
    static const direction_t dirs_king[8] = {-9, -8, -7, -1, 1, 7, 8, 9};
    static const direction_t dirs_knight[8] = {-17, -15, -10, -6, 6, 10, 15, 17};
    static const direction_t dirs_bishop[4] = {NORTH_EAST, NORTH_WEST, SOUTH_EAST, SOUTH_WEST};
    static const direction_t dirs_rook[4] = {SOUTH, WEST, NORTH, EAST};

    // Пешки
    for (square_t sq = SQ_A1; sq <= SQ_H8; ++sq) {
        const square_t nw = sq + NORTH_WEST;
        const square_t ne = sq + NORTH_EAST;
        const square_t sw = sq + SOUTH_WEST;
        const square_t se = sq + SOUTH_EAST;

        if (is_square_valid(nw) && dist_square(sq, nw) == 1)
            bb_set(&raw_attacks_pawn[WHITE][sq], nw);
        if (is_square_valid(ne) && dist_square(sq, ne) == 1)
            bb_set(&raw_attacks_pawn[WHITE][sq], ne);
        if (is_square_valid(sw) && dist_square(sq, sw) == 1)
            bb_set(&raw_attacks_pawn[BLACK][sq], sw);
        if (is_square_valid(se) && dist_square(sq, se) == 1)
            bb_set(&raw_attacks_pawn[BLACK][sq], se);
    }
    for (square_t sq = SQ_A1; sq <= SQ_H8; ++sq) {
        // Король и конь
        for (int i = 0; i < 8; ++i) {
            const square_t knight_to = sq + dirs_knight[i];
            const square_t king_to = sq + dirs_king[i];
            if (is_square_valid(knight_to) && dist_square(sq, knight_to) == 2) 
                bb_set(&raw_attacks_pieces[KNIGHT][sq], knight_to);
            if (is_square_valid(king_to) && dist_square(sq, king_to) == 1) 
                bb_set(&raw_attacks_pieces[KING][sq], king_to);
        }

        // Скользящие
        for (int i = 0; i < 4; ++i) {
            raw_attacks_pieces[ROOK][sq]   |= dumb7fill(dirs_rook[i], bb_square(sq), ~UINT64_C(0));
            raw_attacks_pieces[BISHOP][sq] |= dumb7fill(dirs_bishop[i], bb_square(sq), ~UINT64_C(0));
        }
    }
    for (square_t sq = SQ_A1; sq <= SQ_H8; ++sq) {
        raw_attacks_pieces[QUEEN][sq] = raw_attacks_pieces[ROOK][sq] | raw_attacks_pieces[BISHOP][sq];
    }
}