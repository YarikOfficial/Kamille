#include <limits.h>

#include "evaluate.h"
#include "position.h"

int evaluate(position_t *pos) {
    int eval = 0;
    int phase = 0; // Фаза игры
    int king_mg = 0, king_eg = 0; // Оценка королей по двум pst
    int pawns[COLOR_COUNT][BOARD_FILE_COUNT] = {0}; // Для сдвоенных пешек
    int bishops[COLOR_COUNT] = {0};
    int rooks[COLOR_COUNT][BOARD_FILE_COUNT] = {0};
    for (int rank = 0; rank < BOARD_RANK_COUNT; ++rank) {
    for (int file = 0; file < BOARD_FILE_COUNT; ++file)
    {
        piece_t piece = get_piece(pos, (square_t){rank, file});
        if (match_piece(piece, PIECE_NONE)) continue;

        int piece_value = 0;
        switch (type(piece))
        {
        case PIECE_PAWN:
            piece_value = VALUE_PAWN + pawn_pst[pst_rank(rank, color(piece))][file];
            pawns[is_white(piece)][file]++;
            break;
        case PIECE_KNIGHT:
            piece_value = VALUE_KNIGHT + knight_pst[pst_rank(rank, color(piece))][file];;
            phase += VALUE_KNIGHT;
            break;
        case PIECE_BISHOP:
            piece_value = VALUE_BISHOP + bishop_pst[pst_rank(rank, color(piece))][file];;
            phase += VALUE_BISHOP;
            bishops[is_white(piece)]++;
            break;
        case PIECE_ROOK:
            piece_value = VALUE_ROOK + rook_pst[pst_rank(rank, color(piece))][file];;
            phase += VALUE_ROOK;
            rooks[is_white(piece)][file]++;
            break;
        case PIECE_QUEEN:
            piece_value = VALUE_QUEEN + queen_pst[pst_rank(rank, color(piece))][file];;
            phase += VALUE_QUEEN;
            break;
        case PIECE_KING:
            // Черные и белые вносят вклад
            king_mg += color(piece) * king_mg_pst[pst_rank(rank, color(piece))][file];
            king_eg += color(piece) * king_eg_pst[pst_rank(rank, color(piece))][file];
            break;
        default:
            break;
        }

        if (!is_white(piece)) piece_value = -piece_value;

        eval += piece_value;
    }}

    // Сглаживаем эндшпиль и миттельшпиль королей
    if (phase > MAX_PHASE) phase = MAX_PHASE;
    eval += (king_eg * (MAX_PHASE - phase) + king_mg * phase) / MAX_PHASE;

    // Дополнительные факторы
    for (int f = 0; f < BOARD_FILE_COUNT; ++f) {
        // Сдвоенные пешки
        if (pawns[1][f] > 1) eval += pawns[1][f] * VALUE_DOUBLE_PAWNS; // белые
        if (pawns[0][f] > 1) eval -= pawns[0][f] * VALUE_DOUBLE_PAWNS; // черные
        
        // Изолированные пешки
        if (pawns[1][f] > 0 && // белые
            (f == 0                    || pawns[1][f - 1] == 0) && 
            (f == BOARD_FILE_COUNT - 1 || pawns[1][f + 1] == 0))
            eval += VALUE_ISOLATED_PAWNS;
        if (pawns[0][f] > 0 && // черные
            (f == 0                    || pawns[0][f - 1] == 0) && 
            (f == BOARD_FILE_COUNT - 1 || pawns[0][f + 1] == 0))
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