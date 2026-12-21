#include <limits.h>

#include "evaluate.h"
#include "bitboard.h"
#include "chess_types.h"
#include "position.h"
#include "profile.h"

static inline int phase_lerp(int phase, int mg, int eg) {
    return (eg * (MAX_PHASE - phase) + mg * phase) / MAX_PHASE;
}

int evaluate(position_t *pos) {
    PSTART(9, "Eval Get Pieces");
    // Получаем позиции фигур
    bb_t pawns[COLOR_NB] = { get_piece_bb(pos, PAWN, BLACK), get_piece_bb(pos, PAWN, WHITE) };
    bb_t rooks[COLOR_NB] = { get_piece_bb(pos, ROOK, BLACK), get_piece_bb(pos, ROOK, WHITE) };
    bb_t bishops[COLOR_NB] = { get_piece_bb(pos, BISHOP, BLACK), get_piece_bb(pos, BISHOP, WHITE) };
    bb_t knights[COLOR_NB] = { get_piece_bb(pos, KNIGHT, BLACK), get_piece_bb(pos, KNIGHT, WHITE) };
    bb_t queens[COLOR_NB] = { get_piece_bb(pos, QUEEN, BLACK), get_piece_bb(pos, QUEEN, WHITE) };
    bb_t kings[COLOR_NB] = { find_king(pos, BLACK), find_king(pos, WHITE) };
    // Считаем фигуры
    int npawns[COLOR_NB] = { bb_popcount(pawns[BLACK]), bb_popcount(pawns[WHITE]) };
    int nrooks[COLOR_NB] = { bb_popcount(rooks[BLACK]), bb_popcount(rooks[WHITE]) };
    int nbishops[COLOR_NB] = { bb_popcount(bishops[BLACK]), bb_popcount(bishops[WHITE]) };
    int nknights[COLOR_NB] = { bb_popcount(knights[BLACK]), bb_popcount(knights[WHITE]) };
    int nqueens[COLOR_NB] = { bb_popcount(queens[BLACK]), bb_popcount(queens[WHITE]) };
    PEND(9);

    // Проверяем ничью по материалу
    if (npawns[WHITE] + npawns[BLACK] + 
        nrooks[WHITE] + nrooks[BLACK] + 
        nqueens[WHITE] + nqueens[BLACK] == 0 
        &&
        nknights[WHITE] + nknights[BLACK] + 
        nbishops[WHITE] + nbishops[BLACK] <= 1)
    {
        return VALUE_DRAW;
    }

    PSTART(10, "Eval Baseline");
    int phase = 0; // Фаза игры
    int value_mg[PIECETYPE_NB] = {};
    int value_eg[PIECETYPE_NB] = {};
    // Мобильность фигур для эвристики
    int mobility[COLOR_NB][PIECETYPE_NB] = {};
    bb_t everybody = occupancy_all(pos);

    for (color_t us = 0; us < COLOR_NB; ++us) {
        for (piecetype_t piecetype = PAWN; piecetype <= KING; ++piecetype) {
            bb_t bb = get_piece_bb(pos, piecetype, us);
            while (bb) {
                square_t sq = bb_pop(&bb);
                const piece_t piece = to_piece(piecetype, us);
                // Добавляем значения фигур в будущую оценку
                value_mg[piecetype] += (us == WHITE ? 1 : -1) * (piece_values[piecetype] + mg_pst[piece][sq]);
                value_eg[piecetype] += (us == WHITE ? 1 : -1) * (piece_values[piecetype] + eg_pst[piece][sq]);

                if (piecetype != PAWN) {
                    // Добавляем фигуры кроме пешек в фазу
                    phase += piece_values[piecetype];

                    // Мобильность фигур
                    piecetype_t virtual_pt = piecetype == KING ? QUEEN : piecetype;
                    bb_t moves = bb_attacks(virtual_pt, sq, everybody);
                    moves &= ~pos->occupancy[us];
                    mobility[us][piecetype] += bb_popcount(moves);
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
    PEND(10);

    // ЭВРИСТИКИ
    PSTART(11, "Eval Heuristics");

    // Мобильность
    for (piecetype_t piecetype = KNIGHT; piecetype <= QUEEN; ++piecetype)
        eval += mobility[WHITE][piecetype] * value_mobility[piecetype];
    for (piecetype_t piecetype = KNIGHT; piecetype <= QUEEN; ++piecetype)
        eval -= mobility[BLACK][piecetype] * value_mobility[piecetype];

    // Безопасность короля
    // Виртуальная мобильность
    int nsliding[COLOR_NB] = {
        nrooks[BLACK] + nbishops[BLACK] + nqueens[BLACK],
        nrooks[WHITE] + nbishops[WHITE] + nqueens[WHITE],
    };
    eval += mobility[WHITE][KING] * value_mobility[KING] * nsliding[BLACK] / 5;
    eval -= mobility[BLACK][KING] * value_mobility[KING] * nsliding[WHITE] / 5;

    // Пешечный щит
    bb_t wshield = bb_square(kings[WHITE]);
    wshield = shift_nw(wshield) | shift_n(wshield) | shift_ne(wshield);
    wshield |= shift_n(wshield);
    eval += bb_popcount(wshield & pawns[WHITE]) * VALUE_PAWN_SHIELD_PER_SQ * nsliding[BLACK] / 5;;
    bb_t bshield = bb_square(kings[BLACK]);
    bshield = shift_sw(bshield) | shift_s(bshield) | shift_se(bshield);
    bshield |= shift_s(bshield);
    eval -= bb_popcount(bshield & pawns[BLACK]) * VALUE_PAWN_SHIELD_PER_SQ * nsliding[WHITE] / 5;;

    // Пешечный шторм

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
    if (nbishops[WHITE] >= 2) eval += VALUE_BISHOP_PAIR;
    if (nbishops[BLACK] >= 2) eval -= VALUE_BISHOP_PAIR;

    // Бонус за право хода
    eval += is_white_move(pos) ? VALUE_TEMPO : -VALUE_TEMPO;

    // Зачистка (Mop-up)
    if (pawns[BLACK] == 0 && eval >= MOPUP_THESHHOLD)
        eval += 4.7 * cmd(kings[BLACK]) + 1.6 * (14 - md(kings[BLACK], kings[WHITE]));
    if (pawns[WHITE] == 0 && eval <= -MOPUP_THESHHOLD)
        eval -= 4.7 * cmd(kings[WHITE]) + 1.6 * (14 - md(kings[BLACK], kings[WHITE]));
    
    PEND(11);
    return eval;
}
