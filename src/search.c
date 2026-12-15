#include "search.h"
#include "evaluate.h"
#include "make_move.h"
#include "position.h"
#include "profile.h"
#include "move_generator.h"
#include "zobrist.h"
#include "engine.h"

#include <string.h>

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
    if (entry->hash != position_hash_peek(pos)) return false;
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
    if (score >= VALUE_MATE - MOVES_MAX) score += d;
    if (score <= -(VALUE_MATE - MOVES_MAX)) score -= d;
    return score;
}

static bool is_mate(position_t *pos, int move_count) {
    return move_count == 0 && is_king_in_check(pos, side_to_move(pos));
}

static bool is_3rep(position_t *pos) {
    int pos_repeats = 0;
    zhash_t hash = position_hash_peek(pos);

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

static bool any_draw_moves(position_t *pos) {
    move_t moves[MOVES_MAX];
    int move_count = generate_legal(pos, moves);
    bool is_draw = false;
    for (int i = 0; i < move_count && !is_draw; ++i) {
        flags_t old_flags = pos->flags;
        make_move(pos, &moves[i]);
        is_draw = is_50move(pos) || is_3rep(pos);
        unmake_move(pos, old_flags, &moves[i]);
    }
    return is_draw;
}

// Является ли ничьей по 50 ходам или 3 повторениям или по ответу оппонента
static bool is_entry_draw(tt_entry_t *entry, position_t *pos) {
    if (entry->score <= VALUE_DRAW) return false; // хуже не будет

    flags_t old_flags = pos->flags;
    make_move(pos, &entry->best_move);
    bool is_draw = is_50move(pos) || is_3rep(pos) || any_draw_moves(pos);
    unmake_move(pos, old_flags, &entry->best_move);

    return is_draw;
}

// CAN ONLY IN MOVE ORDER
static inline bool is_same_move(move_t *a, move_t *b) {
    return match_piece(a->piece, b->piece) &&
           match_piece(a->capture, b->capture) &&
           match_square(a->from, b->from) &&
           match_square(a->to, b->to)     &&
           a->promote_to == b->promote_to;
}

static inline int MVV_LVA(int value, piece_t victim, piece_t attacker) {
  return value + (type(victim) - type(attacker));
}

piece_t get_smallest_attacker() {
    return PIECE_NONE;
}

static bool SEE(move_t *move) {
    int value = 0;   
    piece_t piece = get_smallest_attacker();
    if (!match_piece(piece, PIECE_NONE))
    {
        // capture
        // recursion
        // uncapture
    }
    return false;
}

static bool is_killer(search_t *search, move_t *move, int ply) {
    for (size_t i = 0; i < SEARCH_KILLER_LIMIT; ++i)
        if (is_same_move(move, &search->killers[ply][i]))
            return true;
    return false;
}

static void move_order(search_t *search, position_t *pos, move_t moves[], uint32_t priority[], int move_count, move_t *tt_best, int ply) {
    memset(priority, 0, move_count * sizeof(uint32_t));

    for (int m = 0; m < move_count; ++m) {
        move_t *move = &moves[m];

        // Hash Move
        if (is_same_move(move, tt_best)) priority[m] += PRIORITY_TT_BEST;
        // Captures
        if (is_capture(move))       priority[m] += MVV_LVA(PRIORITY_CAPTURE, move->capture, move->piece);
        // History
        uint64_t history = search->history[is_white_move(pos)][move->from.file][move->from.rank][move->to.file][move->to.rank];
        if (!is_capture(move))      priority[m] += (float)history * PRIORITY_HISTORY / search->cur_depth / search->cur_depth;
        // Promotions
        if (match_piece(move->promote_to, PIECE_QUEEN))  priority[m] += PRIORITY_PROMOTE_Q;
        if (match_piece(move->promote_to, PIECE_KNIGHT)) priority[m] += PRIORITY_PROMOTE_N;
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

static bool has_non_pawns(position_t *pos, color_t side) {
    for (int f = 0; f < BOARD_FILES; ++f) {
    for (int r = 0; r < BOARD_RANKS; ++r) {
        if (is_empty_rf(pos, r, f)) continue;
        piece_t piece = get_piece(pos, (square_t){r,f});
        if (!match_piece(piece, PIECE_PAWN)) return true;
    }}
    return false;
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

    if (ply > SEARCH_QUIESCENCE_DEPTH)
        return is_white_move(pos) ? evaluate(pos) : -evaluate(pos);

    // Достаточно ли времени?
    if (!has_enough_time(search)) {
        engine.stopping = true;
        return VALUE_STOP;
    }

    // Считаем узлы
    search->nodes++;

    // Отсекаем если уже хорошо (Stand-pat)
    int max_score = is_white_move(pos) ? evaluate(pos) : -evaluate(pos);
    if (max_score >= beta) return max_score;
    if (max_score > alpha) alpha = max_score;

    // Генерируем ходы
    move_t moves[MOVES_MAX];
    int move_count = generate_volatile(pos, moves);

    uint32_t priority[MOVES_MAX];
    move_t move_none = MOVE_NONE;
    move_order(search, pos, moves, priority, move_count, &move_none, ply);

    // Проверяем дочерние узлы
    for (int i = 0; i < move_count; ++i) {
        move_t *move = &moves[i];

        int p = find_priority_move(priority, i, move_count);
        swap_moves(&moves[i], &moves[p]);
        swap_prio(&priority[i], &priority[p]);

        flags_t old_flags = pos->flags;
        make_move(pos, move);
        int score = -quiescence(search, pos, ply + 1, -beta, -alpha);
        unmake_move(pos, old_flags, move);

        if (engine.stopping) return VALUE_STOP;

        if (score > max_score) max_score = score;
        if (score > alpha) alpha = score;
        if (alpha >= beta) break;
    }

    return max_score;
}

static void update_pv(search_t *search, int ply, move_t *move) {
    search->pv[ply][0] = *move;
    memcpy(&search->pv[ply][1], &search->pv[ply + 1][0], search->pv_len[ply + 1] * sizeof(move_t));
    search->pv_len[ply] = search->pv_len[ply + 1] + 1;
}

int negamax(search_t *search, position_t *pos, int alpha, int beta, uint32_t depth, int ply) {
    if (engine.stopping) return VALUE_STOP;
    if (ply >= MOVES_MAX) return is_white_move(pos) ? evaluate(pos) : -evaluate(pos);

    search->pv_len[ply] = 0;

    PROF_START(0, "Time Check");

    // Достаточно ли времени?
    if (!has_enough_time(search)) {
        engine.stopping = true;
        return VALUE_STOP;
    }

    // Считаем узлы
    search->nodes++;

    PROF_END(0);
    PROF_START(1, "Mate Draw");
    // Ничья
    if (is_50move(pos) || is_3rep(pos)) {
        PROF_END(2);
        return -VALUE_DRAW;
    }
    PROF_END(1);
    PROF_START(2, "TT lookup");

    // Проверяем транспозиционную таблицу
    tt_entry_t tt_entry = tt_read(position_hash_peek(pos));
    if (is_entry_valid(&tt_entry, pos, depth, alpha, beta)
            && !is_entry_draw(&tt_entry, pos)) {
        PROF_END(2);
        if (ply == 0 && !engine.stopping) search->best = tt_entry.best_move;
        return relative_eval(&tt_entry, ply);
    }

    PROF_END(2);
    PROF_START(3, "Null Move");

    // Отсечение нулевым ходом
    bool in_check = is_king_in_check(pos, side_to_move(pos));
    if (can_null_move_prune(pos, beta, ply, depth, in_check)) {
        flags_t old_flags = pos->flags;
        make_null_move(pos);

        int r = 2 + depth / 6;
        int value = -negamax(search, pos, -beta, -beta + 1, depth - 1 - r, ply + 1);

        PROF_START(3, "Null Move");
        unmake_null_move(pos, old_flags);

        if (engine.stopping) { 
            PROF_END(3);
            return VALUE_STOP;
        }
        if (value >= beta && abs(value) <= VALUE_MATE - MOVES_MAX) {
            PROF_END(3);
            return value;
        }
    }

    PROF_END(3);

    // Лист
    if (depth == 0) {
        if (in_check) // Не заканчиваем поиск на шахе
            depth = 1;
        else {
            PROF_START(4, "Quiescence");
            int q = quiescence(search, pos, ply, alpha, beta);
            PROF_END(4);
            return q;
        }
    }

    PROF_START(5, "Move Generation");

    // Генерируем ходы
    move_t moves[MOVES_MAX];
    int move_count = generate_legal(pos, moves);

    PROF_END(5);
    PROF_START(1, "Mate Draw");

    // Мат
    if (is_mate(pos, move_count)) {
        PROF_END(1);
        return -(VALUE_MATE - ply);
    }
    // Ничья
    if (is_stalemate(pos, move_count)) {
        PROF_END(1);
        return -VALUE_DRAW;
    }

    PROF_END(1);
    PROF_START(6, "Move ordering");

    // Определяем порядок ходов
    if (position_hash_peek(pos) != tt_entry.hash)
        tt_entry.best_move = MOVE_NONE;

    uint32_t priority[MOVES_MAX];
    move_order(search, pos, moves, priority, move_count, &tt_entry.best_move, ply);

    PROF_END(6);

    // Проверяем дочерние узлы
    int og_alpha = alpha;
    int max_score = -VALUE_INFINITE;
    move_t best_move = MOVE_NONE;
    for (int i = 0; i < move_count; ++i) {
        // Выбираем приоритетный ход
        PROF_START(6, "Move ordering");
        int p = find_priority_move(priority, i, move_count);
        swap_moves(&moves[i], &moves[p]);
        swap_prio(&priority[i], &priority[p]);
        PROF_END(6);

        move_t *move = &moves[i];

        PROF_START(7, "Make/Unmake");
        flags_t old_flags = pos->flags;
        make_move(pos, move);
        PROF_END(7);

        bool is_late = i >= SEARCH_LMR_NMOVE && depth >= SEARCH_LMR_DEPTH;
        int lmr = is_late ? engine.lmrTable[depth][i] : 0;
        int score = -negamax(search, pos, -beta, -alpha, depth - 1 - lmr, ply + 1);
        // Ход оказался лучше чем думали (Он улучшил альфу)
        if (is_late && score > alpha)
            score = -negamax(search, pos, -beta, -alpha, depth - 1, ply + 1);

        PROF_START(7, "Make/Unmake");
        unmake_move(pos, old_flags, move);
        PROF_END(7);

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
            // Killer moves
            if (is_capture(&best_move)) {
                search->killers[ply][search->killer_count[ply]] = best_move; 
                search->killer_count[ply] = (search->killer_count[ply] + 1) % SEARCH_KILLER_LIMIT;
            }
            else // History
            {
                search->history[is_white_move(pos)][best_move.from.file][best_move.from.rank]
                                                   [best_move.to.file][best_move.to.rank] += depth * depth; 
            }
            break; // Нашли лучше чем позволяют (Beta cutoff)
        }
    }

    PROF_START(8, "Write");

    // Определяем тип оценки (Fail если вышли за окно [alpha, beta])
    score_type_t score_type;
    if      (max_score >= beta)     score_type = SCORE_LOWER; // Fail High (нашли лучше чем позволят)
    else if (max_score <= og_alpha) score_type = SCORE_UPPER; // Fail Low (не нашли ничего лучше)
    else                            score_type = SCORE_EXACT; // Exact

    // Возвращаем лучший результат
    if (ply == 0 && !engine.stopping && max_score > og_alpha) search->best = best_move;
    tt_write(position_hash_peek(pos), max_score, depth, ply, best_move, score_type, pos->flags.halfmoves);

    PROF_END(8);

    return max_score;
}