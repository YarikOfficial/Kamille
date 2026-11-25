#include <position.h>
#include <search.h>
#include <limits.h>
#include <stdint.h>
#include <string.h>
#include <threads.h>

#include "engine.h"

#include "move_generator.h"
#include "make_move.h"
#include "evaluate.h"
#include "position.h"
#include "zobrist.h"
#include "profile.h"
#include "fen.h"

static engine_t engine;

// Transposition Table
static tt_entry_t tt[TT_SIZE];

void tt_reset() {
    memset(tt, 0, sizeof(tt));
    engine_log("info string transposition table reset\n");
}

static tt_entry_t tt_read(zhash_t hash) {
    return tt[hash & TT_MASK];
}

static void tt_write(zhash_t hash, int score, int depth, 
                     move_t best_move, score_type_t score_type, uint32_t half_moves) {
    tt_entry_t entry = {
        .hash = hash,
        .score = score,
        .depth = depth,
        .best_move = best_move,
        .score_type = score_type,
        .half_moves = half_moves
    };
    tt[hash & TT_MASK] = entry;
}

static bool is_entry_valid(tt_entry_t *entry, position_t *pos, uint32_t depth, int alpha, int beta) {
    if (entry->hash != position_hash_peek(pos)) return false;
    if (entry->depth < depth) return false;
    if (pos->flags.half_moves >= 4 &&
        entry->half_moves != 0 && 
        entry->half_moves != pos->flags.half_moves) return false;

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

static bool is_mate(position_t *pos, int move_count) {
    return move_count == 0 && is_king_in_check(pos, side_to_move(pos));
}

static bool is_3rep(position_t *pos) {
    int pos_repeats = 0;
    zhash_t hash = position_hash_peek(pos);

    for (uint32_t h = 2; h <= pos->flags.half_moves; h += 2) {
        int idx = pos->hash_history_count - 1 - h;
        if (idx < 0) break;

        if (pos->hash_history[idx] == hash)
            pos_repeats++;
    }
    if (pos_repeats >= 2) return true;

    return false;
}

static bool is_draw(position_t *pos, int move_count) {
    // Правило 50 ходов
    if (pos->flags.half_moves >= 100)
        return true;

    // Правило трех повторений
    if (is_3rep(pos)) 
        return true;

    // Пат
    if (move_count == 0 && !is_king_in_check(pos, side_to_move(pos)))
        return true;

    return false;
}

// CAN ONLY IN MOVE ORDER
static inline bool is_same_move(move_t *a, move_t *b) {
    return match_square(a->from, b->from) &&
           match_square(a->to, b->to)     &&
           a->promote_to == b->promote_to;
}

static void move_order(move_t moves[], uint32_t priority[], int move_count, move_t *tt_best) {
    memset(priority, 0, move_count * sizeof(uint32_t));

    for (int m = 0; m < move_count; ++m) {
        move_t *move = &moves[m];

        // Hash Move
        if (is_same_move(move, tt_best)) priority[m] += PRIORITY_TT_BEST;
        // Captures
        if (is_move_capture(move))       priority[m] += PRIORITY_CAPTURE;
        // Promotions
        if (match_piece(move->promote_to, PIECE_QUEEN)) priority[m] += PRIORITY_PROMOTE_Q;
        if (match_piece(move->promote_to, PIECE_KNIGHT)) priority[m] += PRIORITY_PROMOTE_N;
    }
}

static int find_priority_move(uint32_t priority[], int from, int move_count) {
    int best = 0;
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

bool has_enough_time() {
    if (engine.time_budget == 0) return true;

    uint64_t cur_time = get_time_ms();
    uint64_t time_spent = cur_time - engine.start_time;

    return time_spent < engine.time_budget;
}

static int quiescence(position_t *pos, uint32_t ply, int alpha, int beta) {
    if (engine.stopping) return VALUE_STOP;

    if (ply > ENGINE_QUIESCENCE_DEPTH)
        return is_white_move(pos) ? evaluate(pos) : -evaluate(pos);

    // Достаточно ли времени?
    if (engine.cur_depth > 1
            && engine.nodes % ENGINE_CHECK_TIME_NODES == 0 
            && !has_enough_time()) {
        engine.stopping = true;
        return VALUE_STOP;
    }

    // Считаем узлы
    engine.nodes++;

    // Эта позиция
    int max_score = is_white_move(pos) ? evaluate(pos) : -evaluate(pos);
    if (max_score >= beta) return max_score;
    if (max_score > alpha) alpha = max_score;

    // Генерируем ходы
    move_t moves[MOVE_BUFFER_LIMIT];
    int move_count = generate_volatile(pos, moves);

    // Проверяем дочерние узлы
    for (int i = 0; i < move_count; ++i) {
        move_t *move = &moves[i];

        position_flags_t old_flags = pos->flags;
        make_move(pos, move);
        int score = -quiescence(pos, ply + 1, -beta, -alpha);
        unmake_move(pos, old_flags, move);

        if (engine.stopping) return VALUE_STOP;

        if (score > max_score) max_score = score;
        if (score > alpha) alpha = score;
        if (alpha >= beta) break;
    }

    return max_score;
}

static void update_pv(int ply, move_t *move) {
    engine.pv[ply][0] = *move;
    memcpy(&engine.pv[ply][1], &engine.pv[ply + 1][0], engine.pv_len[ply + 1] * sizeof(move_t));
    engine.pv_len[ply] = engine.pv_len[ply + 1] + 1;
}

static int negamax(position_t *pos, uint32_t depth, int alpha, int beta, move_t *return_best) {
    if (engine.stopping) return VALUE_STOP;

    int ply = engine.cur_depth - depth;
    engine.pv_len[ply] = 0;

    PROF_START(0, "Time Check");

    // Достаточно ли времени?
    if (engine.cur_depth > 1
            && engine.nodes % ENGINE_CHECK_TIME_NODES == 0
            && !has_enough_time()) {
        engine.stopping = true;
        return VALUE_STOP;
    }

    // Считаем узлы
    engine.nodes++;

    PROF_END(0);
    PROF_START(1, "Move Generation");

    // Генерируем ходы
    move_t moves[MOVE_BUFFER_LIMIT];
    int move_count = generate_legal(pos, moves);

    PROF_END(1);
    PROF_START(2, "Mate Draw");

    // Мат
    if (is_mate(pos, move_count)) {
        PROF_END(2);
        return -(VALUE_MATE + depth);
    }
    // Ничья
    if (is_draw(pos, move_count)) {
        PROF_END(2);
        return -VALUE_DRAW;
    }

    PROF_END(2);

    // Лист
    if (depth == 0) {
        PROF_START(3, "Quiescence");
        int q = quiescence(pos, depth, alpha, beta);
        PROF_END(3);
        return q;
    }

    PROF_START(4, "TT lookup");

    // Проверяем транспозиционную таблицу
    tt_entry_t tt_entry = tt_read(position_hash_peek(pos));
    if (is_entry_valid(&tt_entry, pos, depth, alpha, beta)) {
        PROF_END(4);
        if (return_best) *return_best = tt_entry.best_move;
        return tt_entry.score;
    }

    PROF_END(4);
    PROF_START(5, "Move ordering");

    // Определяем порядок ходов
    if (position_hash_peek(pos) != tt_entry.hash)
        tt_entry.best_move = MOVE_NONE;

    uint32_t priority[MOVE_BUFFER_LIMIT];
    move_order(moves, priority, move_count, &tt_entry.best_move);

    PROF_END(5);

    // Проверяем дочерние узлы
    int og_alpha = alpha;
    int max_score = -VALUE_INFINITE;
    move_t best_move = MOVE_NONE;
    for (int i = 0; i < move_count; ++i) {
        // Выбираем приоритетный ход
        PROF_START(5, "Move ordering");
        int p = find_priority_move(priority, i, move_count);
        swap_moves(&moves[i], &moves[p]);
        swap_prio(&priority[i], &priority[p]);
        PROF_END(5);

        move_t *move = &moves[i];

        PROF_START(6, "Make/Unmake");
        position_flags_t old_flags = pos->flags;
        make_move(pos, move);
        PROF_END(6);

        int score = -negamax(pos, depth - 1, -beta, -alpha, NULL);

        PROF_START(6, "Make/Unmake");
        unmake_move(pos, old_flags, move);
        PROF_END(6);

        if (engine.stopping) return VALUE_STOP;

        // Новый лучший ход
        if (score > max_score) { 
            max_score = score;
            best_move = *move;
        }
        if (score > alpha) {
            alpha = score; // Нашли лучше чем дано
            // Principle Variation
            if (score < beta) update_pv(ply, move);
        }
        if (alpha >= beta) break;         // Нашли лучше чем позволяют
    }

    PROF_START(7, "Write");

    // Определяем тип оценки (Fail если вышли за окно [alpha, beta])
    score_type_t score_type;
    if      (max_score >= beta)     score_type = SCORE_LOWER; // Fail High (нашли лучше чем позволят)
    else if (max_score <= og_alpha) score_type = SCORE_UPPER; // Fail Low (не нашли ничего лучше)
    else                            score_type = SCORE_EXACT; // Exact

    // Возвращаем лучший результат
    if (return_best) *return_best = best_move;
    tt_write(position_hash_peek(pos), max_score, depth, best_move, score_type, pos->flags.half_moves);

    PROF_END(7);

    return max_score;
}

void calc_time_budget()
{
    bool white = is_white_move(&engine.pos);

    uint64_t time_limit = white ? engine.wtime : engine.btime;
    if (time_limit == 0) { engine.time_budget = 0; return; }
    uint64_t time_inc = white ? engine.winc : engine.binc;

    uint64_t moves_left = engine.movestogo != 0 ? engine.movestogo : 30;
    uint64_t time_budget = time_limit / moves_left;
    if (time_limit <= 1000)       time_budget += time_limit / 10;
    else if (time_limit <= 3000)  time_budget += time_limit / 20;
    else if (time_limit <= 10000) time_budget += time_limit / 30;
    time_budget += (time_inc * 3/4);
    
    uint64_t cap = time_limit / 2;
    if (time_budget > cap)  time_budget = cap;
    if (time_budget < 10)   time_budget = 10;

    engine.time_budget = time_budget;
}

void engine_search() {
    // Сколько времени выделить на ход
    engine.start_time = get_time_ms();
    calc_time_budget();

    int alpha = -VALUE_INFINITE;
    int beta = VALUE_INFINITE;

    // Итеративное углубление
    move_t best_move = MOVE_NONE;
    for (engine.cur_depth = 1; engine.cur_depth <= engine.depth; ++engine.cur_depth) {
        engine.nodes = 0;

        // Ищем лучший ход
        move_t iter_best = MOVE_NONE;
        int score = negamax(&engine.pos, engine.cur_depth, alpha, beta, &iter_best);
        if (score == VALUE_STOP) break;

        // Aspiration Window
        if (engine.cur_depth >= ENGINE_AW_DEPTH)
        {
            if (score <= alpha) {
                alpha /= ENGINE_AW_MISS_MULT;
                engine.cur_depth--;
                continue;
            }
            if (score >= beta) {
                beta *= ENGINE_AW_MISS_MULT;
                engine.cur_depth--;
                continue;
            }
            alpha = score - ENGINE_AW_WIDTH;
            beta = score + ENGINE_AW_WIDTH;
        }

        // Лучший ход
        best_move = iter_best;

        // Лог
        uint64_t time_ms = get_time_ms() - engine.start_time;
        uint64_t nps = time_ms > 0 ? (double)engine.nodes * 1000 / time_ms : 0;
        engine_log("info depth %d score cp %d nodes %llu nps %llu time %llu pv", 
                            engine.cur_depth, score, engine.nodes, nps, time_ms);
        for (int d = 0; d < engine.pv_len[0] && d < engine.cur_depth; ++d) {
            print_move(&engine.pv[0][d], " ");
        }
        putchar('\n');

        // Мягкий лимит по времени
        if (engine.time_budget != 0 && time_ms > engine.time_budget * ENGINE_TIME_SOFT_LIM)
            break;
    }

    if (match_square(best_move.to, SQUARE_NONE)) {
        engine_error("Couldn't find any moves");      
    }
    else {
        println_move(&best_move, "bestmove ");
        fflush(stdout);
    }
}

int engine_routine(void *arg) {
    (void)arg;

    engine.status = ENGINE_WAITING;

    while (engine.status != ENGINE_INACTIVE) {
        if (engine.status == ENGINE_SEARCHING) {
            engine_search();

            engine.status = ENGINE_WAITING;
            engine.stopping = false;
        }
        else {
            struct timespec ts = {0, 1000000};
            nanosleep(&ts, NULL);
        }
    }

    return 0;
}

void engine_start() {
    if (engine.status != ENGINE_INACTIVE) return;

    // Генерируем хеш ключи для фигур
    zobrist_generate_keys();

    // Устанавливаем дефолтную позицию
    engine.depth = ENGINE_DEFAULT_DEPTH;
    position_set_fen(&engine.pos, FEN_STARTPOS);

    // Генерируем хеш для позиции
    engine.pos.hash_history_count = 0;
    position_hash_push(&engine.pos, zobrist_compute(&engine.pos));

    // Создаем поток
    if (thrd_create(&engine.thread, engine_routine, NULL) != thrd_success)
        engine_error("failed to start a thread");

    // Ждем начала потока
    while (engine.status != ENGINE_WAITING)
        thrd_yield();    
}

void engine_go(uint64_t wtime, uint64_t winc, uint64_t btime, uint64_t binc, uint64_t movestogo) {
    if (engine.status != ENGINE_WAITING) return;

    engine.wtime = wtime;
    engine.winc = winc;
    engine.btime = btime;
    engine.binc = binc;
    engine.movestogo = movestogo;

    engine.stopping = false;
    engine.status = ENGINE_SEARCHING;
}

void engine_stop() {
    if (engine.status != ENGINE_SEARCHING) return;

    engine.stopping = true;
}

bool engine_is_ready() {
    return engine.status == ENGINE_WAITING;
}

position_t* engine_get_position() {
    return &engine.pos;
}

void engine_set_depth(uint32_t depth) {
    engine.depth = depth;
}