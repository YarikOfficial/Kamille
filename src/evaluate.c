#include <limits.h>

#include "evaluate.h"
#include "position.h"

static inline int phase_lerp(int phase, int mg, int eg) {
    return (eg * (MAX_PHASE - phase) + mg * phase) / MAX_PHASE;
}

int evaluate(position_t *pos) {
    int phase = 0; // Фаза игры
    int value_mg[PIECETYPE_NB] = {};
    int value_eg[PIECETYPE_NB] = {};
    // Дополнительные данные для эвристик
    int pawns[COLOR_NB][FILES] = {0}; // Для сдвоенных пешек
    int bishops[COLOR_NB] = {0}; // Для пар слонов
    int rooks[COLOR_NB][FILES] = {0}; // Для открытых линий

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
                if (piecetype != PAWN) phase += piece_values[piecetype];
            }
        }
    }

    int eval = 0;
    // Сглаживаем эндшпиль и миттельшпиль
    if (phase > MAX_PHASE) phase = MAX_PHASE;
    for (piecetype_t piecetype = PAWN; piecetype <= KING; ++piecetype) {
        eval += phase_lerp(phase, value_mg[piecetype], value_eg[piecetype]);
    }

    // Дополнительные факторы
    // for (int f = 0; f < FILES; ++f) {
    //     // Сдвоенные пешки
    //     if (pawns[1][f] > 1) eval += pawns[1][f] * VALUE_DOUBLE_PAWNS; // белые
    //     if (pawns[0][f] > 1) eval -= pawns[0][f] * VALUE_DOUBLE_PAWNS; // черные
        
    //     // Изолированные пешки
    //     if (pawns[1][f] > 0 && // белые
    //         (f == 0                    || pawns[1][f - 1] == 0) && 
    //         (f == FILES - 1 || pawns[1][f + 1] == 0))
    //         eval += VALUE_ISOLATED_PAWNS;
    //     if (pawns[0][f] > 0 && // черные
    //         (f == 0                    || pawns[0][f - 1] == 0) && 
    //         (f == FILES - 1 || pawns[0][f + 1] == 0))
    //         eval -= VALUE_ISOLATED_PAWNS;

    //     // Ладья на открытой линии
    //     if (pawns[0][f] == 0 && pawns[1][f] == 0)
    //     {
    //         if (rooks[1][f] > 0) eval += VALUE_ROOK_ON_OPEN;
    //         if (rooks[0][f] > 0) eval -= VALUE_ROOK_ON_OPEN;
    //     }

    //     // Ладья на полуоткрытой линии
    //     if (pawns[1][f] == 0 && pawns[0][f] > 0 && rooks[1][f] > 0)
    //         eval += VALUE_ROOK_ON_HALF_OPEN;
    //     if (pawns[0][f] == 0 && pawns[1][f] > 0 && rooks[0][f] > 0)
    //         eval -= VALUE_ROOK_ON_HALF_OPEN;
    // }

    // // Пара слонов
    // eval += bishops[1] >= 2 ? VALUE_BISHOP_PAIR : 0;
    // eval -= bishops[0] >= 2 ? VALUE_BISHOP_PAIR : 0;

    // Бонус за право хода
    eval += is_white_move(pos) ? VALUE_TEMPO : -VALUE_TEMPO;
    
    return eval;
}
