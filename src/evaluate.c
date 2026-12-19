#include <limits.h>

#include "evaluate.h"
#include "position.h"

static inline int phase_lerp(int phase, int mg, int eg) {
    return (eg * (MAX_PHASE - phase) + mg * phase) / MAX_PHASE;
}

static inline int pst_rank(int rank, color_t c) {
    return c == WHITE ? rank : RANKS - rank - 1;
}

int evaluate(position_t *pos) {
    int phase = 0; // Фаза игры
    int value_mg[PIECE_NB] = {};
    int value_eg[PIECE_NB] = {};
    // Дополнительные данные для эвристик
    int pawns[COLOR_NB][FILES] = {0}; // Для сдвоенных пешек
    int bishops[COLOR_NB] = {0}; // Для пар слонов
    int rooks[COLOR_NB][FILES] = {0}; // Для открытых линий

    for (piece_t p = BLACK_PAWN; p < PIECE_NB; ++p) {
        bb_t bb = pos->pieces[p];
        while (bb) {
            square_t sq = bb_pop(&bb);
            value_mg[p] += piece_values[p] + mg_pst[p][sq];
            value_eg[p] += piece_values[p] + eg_pst[p][sq];
            if (type(p) != PAWN) phase += abs(piece_values[p]);
        }
    }

    int eval = 0;
    // Сглаживаем эндшпиль и миттельшпиль
    if (phase > MAX_PHASE) phase = MAX_PHASE;
    eval += phase_lerp(phase, value_mg[BLACK_PAWN],   value_eg[BLACK_PAWN]);
    eval += phase_lerp(phase, value_mg[BLACK_KNIGHT], value_eg[BLACK_KNIGHT]);
    eval += phase_lerp(phase, value_mg[BLACK_BISHOP], value_eg[BLACK_BISHOP]);
    eval += phase_lerp(phase, value_mg[BLACK_ROOK],   value_eg[BLACK_ROOK]);
    eval += phase_lerp(phase, value_mg[BLACK_QUEEN],  value_eg[BLACK_QUEEN]);
    eval += phase_lerp(phase, value_mg[BLACK_KING],   value_eg[BLACK_KING]);
    eval += phase_lerp(phase, value_mg[WHITE_PAWN],   value_eg[WHITE_PAWN]);
    eval += phase_lerp(phase, value_mg[WHITE_KNIGHT], value_eg[WHITE_KNIGHT]);
    eval += phase_lerp(phase, value_mg[WHITE_BISHOP], value_eg[WHITE_BISHOP]);
    eval += phase_lerp(phase, value_mg[WHITE_ROOK],   value_eg[WHITE_ROOK]);
    eval += phase_lerp(phase, value_mg[WHITE_QUEEN],  value_eg[WHITE_QUEEN]);
    eval += phase_lerp(phase, value_mg[WHITE_KING],   value_eg[WHITE_KING]);

    // Дополнительные факторы
    for (int f = 0; f < FILES; ++f) {
        // Сдвоенные пешки
        if (pawns[1][f] > 1) eval += pawns[1][f] * VALUE_DOUBLE_PAWNS; // белые
        if (pawns[0][f] > 1) eval -= pawns[0][f] * VALUE_DOUBLE_PAWNS; // черные
        
        // Изолированные пешки
        if (pawns[1][f] > 0 && // белые
            (f == 0                    || pawns[1][f - 1] == 0) && 
            (f == FILES - 1 || pawns[1][f + 1] == 0))
            eval += VALUE_ISOLATED_PAWNS;
        if (pawns[0][f] > 0 && // черные
            (f == 0                    || pawns[0][f - 1] == 0) && 
            (f == FILES - 1 || pawns[0][f + 1] == 0))
            eval -= VALUE_ISOLATED_PAWNS;

        // Ладья на открытой линии
        if (pawns[0][f] == 0 && pawns[1][f] == 0)
        {
            if (rooks[1][f] > 0) eval += VALUE_ROOK_ON_OPEN;
            if (rooks[0][f] > 0) eval -= VALUE_ROOK_ON_OPEN;
        }

        // Ладья на полуоткрытой линии
        if (pawns[1][f] == 0 && pawns[0][f] > 0 && rooks[1][f] > 0)
            eval += VALUE_ROOK_ON_HALF_OPEN;
        if (pawns[0][f] == 0 && pawns[1][f] > 0 && rooks[0][f] > 0)
            eval -= VALUE_ROOK_ON_HALF_OPEN;
    }

    // Пара слонов
    eval += bishops[1] >= 2 ? VALUE_BISHOP_PAIR : 0;
    eval -= bishops[0] >= 2 ? VALUE_BISHOP_PAIR : 0;

    // Бонус за право хода
    eval += is_white_move(pos) ? VALUE_TEMPO : -VALUE_TEMPO;
    
    return eval;
}