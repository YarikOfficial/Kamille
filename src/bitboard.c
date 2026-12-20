#include "bitboard.h"
#include "chess_types.h"
#include "splitmix.h"

#include <stdio.h>
#include <string.h>

#define IDX_BITS_MAX 12
#define IDX_MAX (1 << IDX_BITS_MAX)

static const direction_t dirs_king[8] = {-9, -8, -7, -1, 1, 7, 8, 9};
static const direction_t dirs_knight[8] = {-17, -15, -10, -6, 6, 10, 15, 17};
static const direction_t dirs_bishop[4] = {NORTH_EAST, NORTH_WEST, SOUTH_EAST, SOUTH_WEST};
static const direction_t dirs_rook[4] = {SOUTH, WEST, NORTH, EAST};

// Таблица с ходами на пустой доске
bb_t raw_attacks_pieces[PIECETYPE_NB][SQUARE_NB];
bb_t raw_attacks_pawn[COLOR_NB][SQUARE_NB];

// Таблица с ходами
bb_t magic_attacks[SQUARE_NB * 2 * IDX_MAX];
size_t magic_count = 0;

// Магические числа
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

static bb_t dumb7fill(direction_t dir, bb_t gen, bb_t pro) {
    bb_t flood = 0;
    while (gen) {
        gen = shift_dir(gen, dir) & pro;
        flood |= gen;
    }
    return flood;
}

static bb_t bb_sliding(const direction_t dir[], int dir_count, bb_t gen, bb_t pro) {
    bb_t slide = 0;
    for (int i = 0; i < dir_count; ++i) {
        slide |= dumb7fill(dir[i], gen, pro);
    }
    return slide;
}

bb_t bb_sliding_stopping(const direction_t *directions, square_t square, bb_t occupancy) {
    bb_t attacks = 0;

    for (uint8_t i = 0; i < 4; ++i) {
        for (square_t sqi = square + directions[i];
             is_square_valid(sqi) && dist_square(sqi, sqi - directions[i]) == 1;
             sqi += directions[i]) {
            bb_set(&attacks, sqi);
            if (bb_is_set(occupancy, sqi)) {
                break;
            }
        }
    }

    return attacks;
}

void magic_init_piece(bb_t *attack_table, magic_t *magic_table, const direction_t dirs[4]) {
    splitmix_srand(MAGIC_SEED);

    // Буфер для всех подмножеств занятостей в маске 
    bb_t occ[IDX_MAX];
    size_t occ_count;

    // Хеш таблица для проверки коллизий магического числа
    bool idxs[IDX_MAX] = {};

    for (square_t sq = SQ_A1; sq <= SQ_H8; ++sq) {
        magic_t *magic_entry = &magic_table[sq];

        // Дальние края доски
        bb_t edges = ((BB_RANK_1 | BB_RANK_8) & ~bb_square_rank(sq))
                   | ((BB_FILE_A | BB_FILE_H) & ~bb_square_file(sq));
        
        // Маска ходов минус дальние края
        magic_entry->mask = attack_table[sq] & ~edges;
        // Сдвиг для получения реального индекса (необходимо 2^popcount(max_occ) битов для кодировки)
        size_t idx_max = bb_popcount(magic_entry->mask);
        magic_entry->shift = 64 - idx_max;

        // Перебираем и сохраняем все подмножества mask
        occ_count = 0;
        bb_t sub = 0;
        do {
            occ[occ_count++] = sub;
            sub = (sub - magic_entry->mask) & magic_entry->mask;
        } while (sub);

        // Перебираем магические числа
        while (1) {
            // В среднем получается 8 бит на число (1/2 -> 1/4 -> 1/8 вероятность бита)
            magic_entry->magic = splitmix_rand() & splitmix_rand() & splitmix_rand();
            // Обнуляем хеш таблицу
            memset(idxs, 0, sizeof(idxs));

            // Проверяем что индекс корректен для всех занятостей (occupancy)
            bool valid = true;
            for (size_t i = 0; i < occ_count; ++i) {
                // Перебираем индексы
                uint64_t idx = magic_index(magic_entry, occ[i]);
                // Если коллизия, то магическое число не подходит
                if (idxs[idx]) { valid = false; break; }
                idxs[idx] = true;
            }

            // Магическое число подошло
            if (valid) {
                // Записываем откуда начинаются клетки с нашими битбордами
                magic_entry->moves = &magic_attacks[magic_count];
                // Считаем правильные битборды для всех оккупаций
                for (size_t i = 0; i < occ_count; ++i) {
                    uint64_t idx = magic_index(magic_entry, occ[i]);
                    magic_entry->moves[idx] = bb_sliding_stopping(dirs, sq, occ[i]);
                }
                // Сдвигаем до таблицы следующей клетки
                magic_count += 1ULL << idx_max;
                break;
            }
        }
    }
}

void magic_init() {
    magic_init_piece(raw_attacks_pieces[ROOK], rook_magics, dirs_rook);
    magic_init_piece(raw_attacks_pieces[BISHOP], bishop_magics, dirs_bishop);
}

void bb_on_empty_attacks_init() {
    // Атаки на пустой доске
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
        raw_attacks_pieces[ROOK][sq] = bb_sliding(dirs_rook, 4, bb_square(sq), ~UINT64_C(0));
        raw_attacks_pieces[BISHOP][sq] = bb_sliding(dirs_bishop, 4, bb_square(sq), ~UINT64_C(0));
        raw_attacks_pieces[QUEEN][sq] = raw_attacks_pieces[ROOK][sq] | raw_attacks_pieces[BISHOP][sq];
    }
}