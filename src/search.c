#include "search.h"
#include "chess_types.h"
#include "evaluate.h"
#include "make_move.h"
#include "position.h"
#include "profile.h"
#include "move_generator.h"
#include "zobrist.h"
#include "engine.h"

#include <string.h>
#include <stdlib.h>

extern engine_t engine;

// Transposition Table
static tt_entry_t tt[TT_SIZE];

void tt_reset() {
    memset(tt, 0, sizeof(tt));
    printf("info string transposition table reset\n");
    fflush(stdout);
}

tt_entry_t tt_read(zhash_t hash) {
    return tt[hash & TT_MASK];
}

static void tt_write(zhash_t hash, int score, int depth, int ply,
                     move_t best_move, score_type_t score_type, uint32_t halfmoves) {
    tt_entry_t entry = {
        .hash = hash,
        .score = score,
        .depth = depth,
        .ply = ply,
        .best_move = best_move,
        .score_type = score_type,
        .halfmoves = halfmoves
    };
    tt[hash & TT_MASK] = entry;
}

bool is_entry_valid(tt_entry_t *entry, position_t *pos, uint32_t depth, int alpha, int beta) {
    if (entry->hash != pos_hash_peek(pos)) return false;
    if (entry->depth < depth) return false;
    if (entry->halfmoves != pos->flags.halfmoves) return false;

    switch (entry->score_type) {
    case SCORE_LOWER:
        return entry->score >= beta;
    case SCORE_EXACT:
        return true;
    case SCORE_UPPER:
        return entry->score <= alpha;
    }

    return false;
}

int relative_eval(tt_entry_t *tt_entry, int ply) {
    int d = (int)tt_entry->ply - ply;
    int score = tt_entry->score;
    if (score >= VALUE_MATE - SEARCH_DEPTH_MAX) score += d;
    if (score <= -(VALUE_MATE - SEARCH_DEPTH_MAX)) score -= d;
    return score;
}

static bool is_3rep(position_t *pos) {
    int pos_repeats = 0;
    zhash_t hash = pos_hash_peek(pos);

    for (int ply = 2; ply <= pos->flags.halfmoves; ply += 2) {
        int idx = pos->hash_history_count - 1 - ply;
        if (idx < 0) break;
        if (pos->hash_history[idx] == hash)
            pos_repeats++;
    }
    if (pos_repeats >= 2) return true;

    return false;
}

static bool is_50move(position_t *pos) {
    return pos->flags.halfmoves >= 100;
}

static bool is_stalemate(position_t *pos, int move_count) {
    return move_count == 0 && !is_king_in_check(pos, side_to_move(pos));
}

static bool is_mate(position_t *pos, int move_count) {
    return move_count == 0 && is_king_in_check(pos, side_to_move(pos));
}

static bool is_draw(position_t *pos, int move_count) {
    // Правило 50 ходов
    if (is_50move(pos)) return true;
    // Правило трех повторений
    if (is_3rep(pos)) return true;
    // Пат
    if (is_stalemate(pos, move_count)) return true;

    return false;
}

static void dump_search_tree(position_t *pos, int depth, int ply) {
    if (ply == 0) puts("Search Tree:");
    move_t moves[MOVES_MAX];
    int move_count = generate_legal(pos, moves);

    if (is_draw(pos, move_count)) {
        printf(" Draw\n");
        return;
    }
    if (is_mate(pos, move_count)) {
        printf(" Mate\n");
        return;
    }
    if (ply == depth) {
        printf(" %d\n", evaluate(pos));
        return;
    }
    for (int i = 0; i < move_count; ++i) {
        flags_t old_flags = pos->flags;
        make_move(pos, &moves[i]);

        for (int j = 0; j < ply; ++j, putchar(' '));

        print_move(&moves[i], "");
        if (ply < depth - 1) putchar('\n');

        dump_search_tree(pos, depth, ply + 1);

        unmake_move(pos, old_flags, &moves[i]);
    }
    putchar('\n');
}

static inline int MVV_LVA(int value, piece_t victim, piece_t attacker) {
    return value + (make_white(victim) - make_white(attacker));
}

piece_t get_smallest_attacker() {
    return PIECE_NONE;
}

static bool SEE(move_t *move) {
    // int value = 0;   
    // piece_t piece = get_smallest_attacker();
    // if (!match_piece(piece, PIECE_NONE))
    // {
    //     // capture
    //     // recursion
    //     // uncapture
    // }
    return false;
}

static bool is_killer(search_t *search, move_t *move, int ply) {
    for (size_t i = 0; i < SEARCH_KILLER_LIMIT; ++i)
        if (match_move(move, &search->killers[ply][i]))
            return true;
    return false;
}

static void move_order(search_t *search, position_t *pos, move_t moves[], uint32_t priority[], int move_count, move_t *hash_move, int ply) {
    memset(priority, 0, move_count * sizeof(uint32_t));

    for (int m = 0; m < move_count; ++m) {
        move_t *move = &moves[m];

        // Hash Move
        if (match_move(move, hash_move)) priority[m] += PRIORITY_TT_BEST;
        // Captures
        if (is_capture(move))       priority[m] += MVV_LVA(PRIORITY_CAPTURE, move->capture, move->piece);
        // History
        uint64_t history = search->history[is_white_move(pos)][move->from][move->to];
        if (!is_capture(move))      priority[m] += history * PRIORITY_HISTORY / search->cur_depth / search->cur_depth;
        // Promotions
        if (move->promote_to == WHITE_QUEEN || move->promote_to == BLACK_QUEEN)  priority[m] += PRIORITY_PROMOTE_Q;
        if (move->promote_to == WHITE_KNIGHT || move->promote_to == BLACK_KNIGHT) priority[m] += PRIORITY_PROMOTE_N;
        // SEE
        if (SEE(move))       priority[m] += PRIORITY_SEE;
        // Killer
        if (is_killer(search, move, ply)) priority[m] += PRIORITY_KILLER;
    }
}

static int find_priority_move(uint32_t priority[], int from, int move_count) {
    int best = from;
    for (int i = from; i < move_count; ++i)
        if (priority[i] > priority[best])
            best = i;
    return best;
}

static inline void swap_moves(move_t *a, move_t *b) {
    move_t t = *a;
    *a = *b;
    *b = t;
}

static inline void swap_prio(uint32_t *a, uint32_t *b) {
    uint32_t t = *a;
    *a = *b;
    *b = t;
}

static bool can_null_move_prune(position_t *pos, int beta, int ply, int depth, bool in_check) {
    return ply > 0 
        && depth >= 3 
        && !in_check 
        && (is_white_move(pos) ? evaluate(pos) : -evaluate(pos)) >= beta
        && has_non_pawns(pos, side_to_move(pos));
}

bool has_enough_time(search_t *search) {
    if ((search->time_budget > SEARCH_CHECK_LOW_LIMIT) && (search->nodes % SEARCH_CHECK_TIME_NODES != 0)) return true;
    if (search->cur_depth == 1) return true;
    if (search->time_budget == 0) return true;

    uint64_t cur_time = get_time_ms();
    uint64_t time_spent = cur_time - engine.start_time;

    return time_spent < search->time_budget;
}

static int quiescence(search_t *search, position_t *pos, uint32_t ply, int alpha, int beta) {
    if (engine.stopping) return VALUE_STOP;

    // Достаточно ли времени?
    if (!has_enough_time(search)) {
        engine.stopping = true;
        return VALUE_STOP;
    }

    bool in_check = is_king_in_check(pos, side_to_move(pos));
    if (ply > SEARCH_QUIESCENCE_DEPTH_MAX && !in_check)
        return is_white_move(pos) ? evaluate(pos) : -evaluate(pos);

    // Считаем узлы
    search->nodes++;

    move_t moves[MOVES_MAX];
    int move_count;
    int stand_pat = -VALUE_INFINITE;
    if (in_check) {
        // Генерируем все ходы
        move_count = generate_pseudo(pos, moves);
    }
    else {
        // Отсекаем если уже хорошо (Stand-pat)
        stand_pat = is_white_move(pos) ? evaluate(pos) : -evaluate(pos);
        if (stand_pat >= beta) return stand_pat;
        if (stand_pat > alpha) alpha = stand_pat;
        // Генерируем шумные ходы
        move_count = generate_noisy_pseudo(pos, moves);
    }

    if (in_check && move_count == 0) return -(VALUE_MATE - ply);

    uint32_t priority[MOVES_MAX];
    move_t move_none = MOVE_NONE;
    move_order(search, pos, moves, priority, move_count, &move_none, ply);

    // Проверяем дочерние узлы
    int legal_count = 0;
    int max_score = stand_pat;
    for (int i = 0; i < move_count; ++i) {
        move_t *move = &moves[i];

        int p = find_priority_move(priority, i, move_count);
        swap_moves(&moves[i], &moves[p]);
        swap_prio(&priority[i], &priority[p]);

        // Проверка легальности
        if (is_castle_attacked(pos, side_to_move(pos), move)) continue;

        // Delta pruning
        if (is_capture(move) && !in_check && move->promote_to == PIECE_NONE) {
            const int margin = 2 * VALUE_PAWN;
            int gain = move->en_passant ? VALUE_PAWN : piece_values[type(move->capture)];
            if (stand_pat + gain + margin <= alpha) continue;
        }

        flags_t old_flags = pos->flags;
        make_move(pos, move);

        // Проверка легальности
        if (is_king_in_check(pos, opposite(side_to_move(pos)))) { unmake_move(pos, old_flags, move); continue; }

        legal_count++;

        int score = -quiescence(search, pos, ply + 1, -beta, -alpha);
        unmake_move(pos, old_flags, move);

        if (engine.stopping) return VALUE_STOP;

        if (score > max_score) max_score = score;
        if (score > alpha) alpha = score;
        if (alpha >= beta) break;
    }

    if (in_check && legal_count == 0) return -(VALUE_MATE - ply);

    return max_score;
}

static void update_pv(search_t *search, int ply, move_t *move) {
    search->pv[ply][0] = *move;
    memcpy(&search->pv[ply][1], &search->pv[ply + 1][0], search->pv_len[ply + 1] * sizeof(move_t));
    search->pv_len[ply] = search->pv_len[ply + 1] + 1;
}

int negamax(search_t *search, position_t *pos, int alpha, int beta, uint32_t depth, int ply) {
    if (engine.stopping) return VALUE_STOP;

    PSTART(0, "Time Check");
    // Достаточно ли времени?
    if (!has_enough_time(search)) {
        engine.stopping = true;
        PEND(0);
        return VALUE_STOP;
    }
    PEND(0);

    // Достигли предела
    if (ply >= SEARCH_DEPTH_MAX) return is_white_move(pos) ? evaluate(pos) : -evaluate(pos);
    // Обнуляем PV
    search->pv_len[ply] = 0;
    // Считаем узлы
    search->nodes++;

    PSTART(1, "Mate Draw");
    // Ничья
    if (is_50move(pos) || is_3rep(pos)) {
        PEND(1);
        return -VALUE_DRAW;
    }
    PEND(1);
    PSTART(2, "TT lookup");

    // Проверяем транспозиционную таблицу
    tt_entry_t tt_entry = tt_read(pos_hash_peek(pos));
    if (is_entry_valid(&tt_entry, pos, depth, alpha, beta)) {
        PEND(2);
        if (ply == 0) search->best = tt_entry.best_move;
        return relative_eval(&tt_entry, ply);
    }

    PEND(2);

    PSTART(8, "Reverse Futility Pruning");
    // Reverse Futility Pruning
    bool in_check = is_king_in_check(pos, side_to_move(pos));
    if (depth == 1 && ply > 0 && !in_check) {
        const int margin = VALUE_PAWN;
        int eval_rfp = is_white_move(pos) ? evaluate(pos) : -evaluate(pos);
        if (eval_rfp >= beta + margin) {
            PEND(8);
            return eval_rfp; // fail soft
        }
    }

    PEND(8);
    PSTART(3, "Null Move");

    // Отсечение нулевым ходом
    if (can_null_move_prune(pos, beta, ply, depth, in_check)) {
        flags_t old_flags = pos->flags;
        make_null_move(pos);
        PEND(3);

        int r = 2 + depth / 6;
        int value = -negamax(search, pos, -beta, -beta + 1, depth - 1 - r, ply + 1);

        PSTART(3, "Null Move");
        unmake_null_move(pos, old_flags);
        PEND(3);

        if (engine.stopping) return VALUE_STOP;
        if (value >= beta && abs(value) <= VALUE_MATE - SEARCH_DEPTH_MAX) return value;
    }
    PEND(3);

    // Лист
    if (depth == 0) {
        PSTART(4, "Quiescence");
        search->nodes--; // Не считаем узлы дважды (в quiescense)
        int q = quiescence(search, pos, ply, alpha, beta);
        PEND(4);
        return q;
    }

    PSTART(5, "Move Generation");

    // Генерируем ходы
    move_t moves[MOVES_MAX];
    int move_count = generate_pseudo(pos, moves);

    PEND(5);
    PSTART(6, "Move ordering");

    // Определяем порядок ходов
    move_t hash_move = pos_hash_peek(pos) == tt_entry.hash ? tt_entry.best_move : MOVE_NONE;

    uint32_t priority[MOVES_MAX];
    move_order(search, pos, moves, priority, move_count, &hash_move, ply);

    PEND(6);

    // Проверяем дочерние узлы
    int og_alpha = alpha;
    int max_score = -VALUE_INFINITE;
    move_t best_move = MOVE_NONE;
    int legal_count = 0;
    for (int i = 0; i < move_count; ++i) {
        // Выбираем приоритетный ход
        PSTART(6, "Move ordering");
        int p = find_priority_move(priority, i, move_count);
        swap_moves(&moves[i], &moves[p]);
        swap_prio(&priority[i], &priority[p]);
        PEND(6);

        move_t *move = &moves[i];

        // Проверка легальности
        PSTART(12, "Legal Check");
        if (is_castle_attacked(pos, side_to_move(pos), move)) { 
            PEND(12);
            continue;
        }
        PEND(12);

        PSTART(7, "Make/Unmake");
        flags_t old_flags = pos->flags;
        make_move(pos, move);
        PEND(7);

        // Проверка легальности
        PSTART(12, "Legal Check");
        if (is_king_in_check(pos, opposite(side_to_move(pos)))) {
            PEND(12); PSTART(7, "Make/Unmake");
            unmake_move(pos, old_flags, move);
            PEND(7);
            continue;
        }
        PEND(12);

        // Счет легальных ходов
        legal_count++;

        // Principle Variation Search
        int score;
        if (legal_count == 1) {
            score = -negamax(search, pos, -beta, -alpha, depth - 1, ply + 1);
        }
        else {
            // Late Move Reductions
            int lmr = (depth >= LMR_DEPTH && !in_check) ? engine.lmrTable[depth][legal_count-1] : 0;

            score = -negamax(search, pos, -alpha - 1, -alpha, depth - 1 - lmr, ply + 1);
            // Уменьшенный поиск улучшил
            if (lmr > 0 && score > alpha) 
                score = -negamax(search, pos, -alpha - 1, -alpha, depth - 1, ply + 1);
            // Ход реально лучше чем думали
            if (score > alpha && score < beta) 
                score = -negamax(search, pos, -beta, -alpha, depth - 1, ply + 1);
        }

        PSTART(7, "Make/Unmake");
        unmake_move(pos, old_flags, move);
        PEND(7);

        if (engine.stopping) return VALUE_STOP;

        // Новый лучший ход
        if (score > max_score) { 
            max_score = score;
            best_move = *move;
        }

        if (score > alpha) {
            alpha = score;        // Нашли лучше чем дано
            update_pv(search, ply, move); // Principle Variation
        }
        if (score >= beta) { // Beta cutoff
            if (!is_capture(move)) {
                // Killer moves
                search->killers[ply][search->killer_count[ply]] = *move; 
                search->killer_count[ply] = (search->killer_count[ply] + 1) % SEARCH_KILLER_LIMIT;
                // History
                search->history[is_white_move(pos)][move->from][move->to] += depth * depth; 
            }
            break; // Нашли лучше чем позволяют (Beta cutoff)
        }
    }

    PSTART(1, "Mate Draw");

    // Мат
    if (is_mate(pos, legal_count)) {
        PEND(1);
        return -(VALUE_MATE - ply);
    }
    // Ничья
    if (is_stalemate(pos, legal_count)) {
        PEND(1);
        return -VALUE_DRAW;
    }

    PEND(1);
    PSTART(8, "Write");

    // Определяем тип оценки (Fail если вышли за окно [alpha, beta])
    score_type_t score_type;
    if      (max_score >= beta)     score_type = SCORE_LOWER; // Fail High (нашли лучше чем позволят)
    else if (max_score <= og_alpha) score_type = SCORE_UPPER; // Fail Low (не нашли ничего лучше)
    else                            score_type = SCORE_EXACT; // Exact

    // Возвращаем лучший результат
    if (ply == 0 && max_score > og_alpha) search->best = best_move;
    tt_write(pos_hash_peek(pos), max_score, depth, ply, best_move, score_type, pos->flags.halfmoves);

    PEND(8);

    return max_score;
}
