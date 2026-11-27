#include <limits.h>

#include "evaluate.h"
#include "position.h"

int phase_lerp(int phase, int mg, int eg) {
    return (eg * (MAX_PHASE - phase) + mg * phase) / MAX_PHASE;
}

int evaluate(position_t *pos) {
    int phase = 0; // Фаза игры
    int value_mg[PIECE_COUNT] = {};
    int value_eg[PIECE_COUNT] = {};
    // Дополнительные данные для эвристик
    int pawns[COLOR_COUNT][BOARD_FILES] = {0}; // Для сдвоенных пешек
    int bishops[COLOR_COUNT] = {0};
    int rooks[COLOR_COUNT][BOARD_FILES] = {0};
    for (int rank = 0; rank < BOARD_RANKS; ++rank) {
    for (int file = 0; file < BOARD_FILES; ++file)
    {
        piece_t piece = get_piece(pos, (square_t){rank, file});
        if (match_piece(piece, PIECE_NONE)) continue;

        switch (type(piece))
        {
        case PIECE_PAWN:
            value_mg[PIECE_PAWN] += color(piece) * (VALUE_PAWN + pawn_mg_pst[pst_rank(rank, color(piece))][file]);
            value_eg[PIECE_PAWN] += color(piece) * (VALUE_PAWN + pawn_eg_pst[pst_rank(rank, color(piece))][file]);
            pawns[is_white(piece)][file]++;
            break;
        case PIECE_KNIGHT:
            value_mg[PIECE_KNIGHT] += color(piece) * (VALUE_KNIGHT + knight_mg_pst[pst_rank(rank, color(piece))][file]);
            value_eg[PIECE_KNIGHT] += color(piece) * (VALUE_KNIGHT + knight_eg_pst[pst_rank(rank, color(piece))][file]);
            phase += VALUE_KNIGHT;
            break;
        case PIECE_BISHOP:
            value_mg[PIECE_BISHOP] += color(piece) * (VALUE_BISHOP + bishop_mg_pst[pst_rank(rank, color(piece))][file]);
            value_eg[PIECE_BISHOP] += color(piece) * (VALUE_BISHOP + bishop_eg_pst[pst_rank(rank, color(piece))][file]);
            phase += VALUE_BISHOP;
            bishops[is_white(piece)]++;
            break;
        case PIECE_ROOK:
            value_mg[PIECE_ROOK] += color(piece) * (VALUE_ROOK + rook_mg_pst[pst_rank(rank, color(piece))][file]);
            value_eg[PIECE_ROOK] += color(piece) * (VALUE_ROOK + rook_eg_pst[pst_rank(rank, color(piece))][file]);
            phase += VALUE_ROOK;
            rooks[is_white(piece)][file]++;
            break;
        case PIECE_QUEEN:
            value_mg[PIECE_QUEEN] += color(piece) * (VALUE_QUEEN + queen_mg_pst[pst_rank(rank, color(piece))][file]);
            value_eg[PIECE_QUEEN] += color(piece) * (VALUE_QUEEN + queen_eg_pst[pst_rank(rank, color(piece))][file]);
            phase += VALUE_QUEEN;
            break;
        case PIECE_KING:
            // Черные и белые вносят вклад
            value_mg[PIECE_KING] += color(piece) * king_mg_pst[pst_rank(rank, color(piece))][file];
            value_eg[PIECE_KING] += color(piece) * king_eg_pst[pst_rank(rank, color(piece))][file];
            break;
        default:
            break;
        }
    }}

    int eval = 0;
    // Сглаживаем эндшпиль и миттельшпиль
    if (phase > MAX_PHASE) phase = MAX_PHASE;
    eval += phase_lerp(phase, value_mg[PIECE_PAWN],     value_eg[PIECE_PAWN]);
    eval += phase_lerp(phase, value_mg[PIECE_KNIGHT],   value_eg[PIECE_KNIGHT]);
    eval += phase_lerp(phase, value_mg[PIECE_BISHOP],   value_eg[PIECE_BISHOP]);
    eval += phase_lerp(phase, value_mg[PIECE_ROOK],     value_eg[PIECE_ROOK]);
    eval += phase_lerp(phase, value_mg[PIECE_QUEEN],    value_eg[PIECE_QUEEN]);
    eval += phase_lerp(phase, value_mg[PIECE_KING],     value_eg[PIECE_KING]);

    // Дополнительные факторы
    for (int f = 0; f < BOARD_FILES; ++f) {
        // Сдвоенные пешки
        if (pawns[1][f] > 1) eval += pawns[1][f] * VALUE_DOUBLE_PAWNS; // белые
        if (pawns[0][f] > 1) eval -= pawns[0][f] * VALUE_DOUBLE_PAWNS; // черные
        
        // Изолированные пешки
        if (pawns[1][f] > 0 && // белые
            (f == 0                    || pawns[1][f - 1] == 0) && 
            (f == BOARD_FILES - 1 || pawns[1][f + 1] == 0))
            eval += VALUE_ISOLATED_PAWNS;
        if (pawns[0][f] > 0 && // черные
            (f == 0                    || pawns[0][f - 1] == 0) && 
            (f == BOARD_FILES - 1 || pawns[0][f + 1] == 0))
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