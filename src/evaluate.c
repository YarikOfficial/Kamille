#include <limits.h>

#include "evaluate.h"
#include "chess_types.h"
#include "position.h"

static inline int phase_lerp(int phase, int mg, int eg) {
    return (eg * (MAX_PHASE - phase) + mg * phase) / MAX_PHASE;
}

int evaluate(position_t *pos) {
    int phase = 0; // Фаза игры
    int value_mg[PIECETYPE_NB] = {};
    int value_eg[PIECETYPE_NB] = {};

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

    // Эвристики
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
        // Изолированные пешки
        bb_t east_file = shift_e(file);
        bb_t west_file = shift_w(file);
        int neighbours[COLOR_NB] = {
            bb_popcount(pawns[BLACK] & (east_file | west_file)),
            bb_popcount(pawns[WHITE] & (east_file | west_file))
        };
        if (neighbours[WHITE] == 0) eval += file_npawns[WHITE] * VALUE_ISOLATED_PAWNS;
        if (neighbours[BLACK] == 0) eval -= file_npawns[BLACK] * VALUE_ISOLATED_PAWNS;
    }

    // Пара слонов
    if (bb_popcount(bishops[WHITE]) >= 2) eval += VALUE_BISHOP_PAIR;
    if (bb_popcount(bishops[BLACK]) >= 2) eval -= VALUE_BISHOP_PAIR;

    // Бонус за право хода
    eval += is_white_move(pos) ? VALUE_TEMPO : -VALUE_TEMPO;
    
    return eval;
}
