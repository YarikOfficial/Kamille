#include "bitboard.h"
#include "chess_types.h"

#include <stdio.h>

bb_t raw_attacks_pieces[PIECETYPE_NB][SQUARE_NB];
bb_t raw_attacks_pawn[COLOR_NB][SQUARE_NB];

bb_t magic_attacks_rook[SQUARE_NB][4096];
bb_t magic_attacks_bishop[SQUARE_NB][512];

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

void magic_init() {
    for (square_t sq = SQ_A1; sq <= SQ_H8; ++sq) {
        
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

        // Маска pro убирает крайние дальние поля, не влияющие на результат
        bb_t relevant = ~BB_FILE_A & ~BB_FILE_H & ~BB_RANK_1 & ~BB_RANK_8;
        bb_t bb_sq = bb_square(sq);
        // Добавляем край на котором стоим
        relevant = bb_sq & BB_FILE_A ? relevant | BB_FILE_A : relevant;
        relevant = bb_sq & BB_FILE_H ? relevant | BB_FILE_H : relevant;
        relevant = bb_sq & BB_RANK_1 ? relevant | BB_RANK_1 : relevant;
        relevant = bb_sq & BB_RANK_8 ? relevant | BB_RANK_8 : relevant;
        // Убираем углы доски
        relevant &= ~bb_square(SQ_A1) & ~bb_square(SQ_A8) & ~bb_square(SQ_H1) & ~bb_square(SQ_H8);
        // Убираем исходную клетку
        relevant &= ~bb_sq;
        
        // Скользящие
        for (int i = 0; i < 4; ++i) {
            raw_attacks_pieces[ROOK][sq]   |= dumb7fill(dirs_rook[i], bb_square(sq), relevant);
            raw_attacks_pieces[BISHOP][sq] |= dumb7fill(dirs_bishop[i], bb_square(sq), relevant);
        }
    }
    for (square_t sq = SQ_A1; sq <= SQ_H8; ++sq) {
        raw_attacks_pieces[QUEEN][sq] = raw_attacks_pieces[ROOK][sq] | raw_attacks_pieces[BISHOP][sq];
    }
}