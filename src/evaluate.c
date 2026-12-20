#include <limits.h>

#include "evaluate.h"
#include "bitboard.h"
#include "chess_types.h"
#include "position.h"

static inline int phase_lerp(int phase, int mg, int eg) {
    return (eg * (MAX_PHASE - phase) + mg * phase) / MAX_PHASE;
}

int evaluate(position_t *pos) {
    int phase = 0; // Фаза игры
    int value_mg[PIECETYPE_NB] = {};
    int value_eg[PIECETYPE_NB] = {};
    // Мобильность фигур для эвристики
    int mobility[COLOR_NB][PIECETYPE_NB] = {};
    bb_t everybody = occupancy_all(pos);

    for (color_t col = 0; col < COLOR_NB; ++col) {
        for (piecetype_t piecetype = PAWN; piecetype <= KING; ++piecetype) {
            bb_t bb = get_piece_bb(pos, piecetype, col);
            while (bb) {
                square_t sq = bb_pop(&bb);
                const piece_t piece = to_piece(piecetype, col);
                // Добавляем значения фигур в будущую оценку
                value_mg[piecetype] += (col == WHITE ? 1 : -1) * (piece_values[piecetype] + mg_pst[piece][sq]);
                value_eg[piecetype] += (col == WHITE ? 1 : -1) * (piece_values[piecetype] + eg_pst[piece][sq]);
                // Добавляем фигуры кроме пешек в фазу
                if (piecetype != PAWN) {
                    phase += piece_values[piecetype];

                    // Мобильность фигур
                    bb_t moves = bb_attacks(piecetype, sq, everybody);
                    moves &= ~pos->occupancy[col];
                    mobility[col][piecetype] += bb_popcount(moves);
                }
            }
        }
    }

    // Генерируем оценку
    int eval = 0;
    // Ограничиваем фазу (если вдруг станет больше фигур)
    if (phase > MAX_PHASE) phase = MAX_PHASE;
    // Сглаживаем эндшпиль и миттельшпиль
    for (piecetype_t piecetype = PAWN; piecetype <= KING; ++piecetype) {
        eval += phase_lerp(phase, value_mg[piecetype], value_eg[piecetype]);
    }

    // ЭВРИСТИКИ
    // Мобильность
    for (piecetype_t piecetype = KNIGHT; piecetype <= KING; ++piecetype) {
        eval += mobility[WHITE][piecetype] * value_mobility[piecetype];
    }
    for (piecetype_t piecetype = KNIGHT; piecetype <= KING; ++piecetype) {
        eval -= mobility[BLACK][piecetype] * value_mobility[piecetype];
    }

    // Считаем фигуры
    bb_t pawns[COLOR_NB] = {
        get_piece_bb(pos, PAWN, BLACK),
        get_piece_bb(pos, PAWN, WHITE)
    };

    bb_t rooks[COLOR_NB] = {
        get_piece_bb(pos, ROOK, BLACK),
        get_piece_bb(pos, ROOK, WHITE)
    };

    bb_t bishops[COLOR_NB] = {
        get_piece_bb(pos, BISHOP, BLACK),
        get_piece_bb(pos, BISHOP, WHITE)
    };

    for (int f = 0; f < FILES; ++f) {
        bb_t file = bb_file(f);
        // Количество фигур на файле
        int file_npawns[COLOR_NB] = {
            bb_popcount(pawns[BLACK] & file),
            bb_popcount(pawns[WHITE] & file)
        };
        int file_nrooks[COLOR_NB] = {
            bb_popcount(rooks[BLACK] & file),
            bb_popcount(rooks[WHITE] & file)
        };
        // Сдвоенные пешки
        if (file_npawns[WHITE] > 1) eval += (file_npawns[WHITE] - 1) * VALUE_DOUBLE_PAWNS;
        if (file_npawns[BLACK] > 1) eval -= (file_npawns[BLACK] - 1) * VALUE_DOUBLE_PAWNS;
        // Ладья на открытой линии
        if (file_npawns[WHITE] + file_npawns[BLACK] == 0) {
            eval += file_nrooks[WHITE] * VALUE_ROOK_ON_OPEN;
            eval -= file_nrooks[BLACK] * VALUE_ROOK_ON_OPEN;
        }
        // Ладья на полуоткрытой линии
        if (file_npawns[BLACK] > 0 && file_npawns[WHITE] == 0)
            eval += file_nrooks[WHITE] * VALUE_ROOK_ON_HALF_OPEN;
        if (file_npawns[WHITE] > 0 && file_npawns[BLACK] == 0)
            eval -= file_nrooks[BLACK] * VALUE_ROOK_ON_HALF_OPEN;
        // Считаем пешек соседей
        bb_t east_file = shift_e(file);
        bb_t west_file = shift_w(file);
        int neighbours[COLOR_NB] = {
            bb_popcount(pawns[BLACK] & (east_file | west_file)),
            bb_popcount(pawns[WHITE] & (east_file | west_file))
        };
        // Изолированные пешки
        if (neighbours[WHITE] == 0) eval += file_npawns[WHITE] * VALUE_ISOLATED_PAWNS;
        if (neighbours[BLACK] == 0) eval -= file_npawns[BLACK] * VALUE_ISOLATED_PAWNS;
    }
    // Проходные пешки
    bb_t wpawn = pawns[WHITE];
    while (wpawn) {
        square_t sq = bb_pop(&wpawn);
        bb_t file = bb_file(get_file(sq));
        uint8_t rank = get_rank(sq);

        bb_t mask = ~UINT64_C(0);
        mask <<= 8 * (rank + 1);
        mask &= file | shift_e(file) | shift_w(file);

        if ((pawns[BLACK] & mask) == 0) 
            eval += VALUE_PASS_PAWNS * (rank + 1) / RANKS;
    }
    bb_t bpawn = pawns[BLACK];
    while (bpawn) {
        square_t sq = bb_pop(&bpawn);
        bb_t file = bb_file(get_file(sq));
        uint8_t rank = get_rank(sq);

        bb_t mask = ~UINT64_C(0);
        mask >>= 8 * (RANKS - rank);
        mask &= file | shift_e(file) | shift_w(file);

        if ((pawns[WHITE] & mask) == 0) 
            eval -= VALUE_PASS_PAWNS * (RANKS - rank) / RANKS;
    }

    // Пара слонов
    if (bb_popcount(bishops[WHITE]) >= 2) eval += VALUE_BISHOP_PAIR;
    if (bb_popcount(bishops[BLACK]) >= 2) eval -= VALUE_BISHOP_PAIR;

    // Бонус за право хода
    eval += is_white_move(pos) ? VALUE_TEMPO : -VALUE_TEMPO;

    // Зачистка (Mop-up)
    square_t bking = find_king(pos, BLACK);
    square_t wking = find_king(pos, WHITE);
    if (pawns[BLACK] == 0 && eval >= MOPUP_THESHHOLD)
        eval += 4.7 * cmd(bking) + 1.6 * (14 - md(bking, wking));
    if (pawns[WHITE] == 0 && eval <= -MOPUP_THESHHOLD)
        eval -= 4.7 * cmd(wking) + 1.6 * (14 - md(bking, wking));
    
    return eval;
}
