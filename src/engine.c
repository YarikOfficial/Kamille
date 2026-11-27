#include <math.h>
#include <position.h>
#include <search.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <threads.h>

#include "engine.h"

#include "move_generator.h"
#include "make_move.h"
#include "evaluate.h"
#include "position.h"
#include "zobrist.h"
#include "fen.h"
#include "search.h"

engine_t engine;

static void calc_time_budget()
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

static void dump_tt_pv() {
    int depth = engine.cur_depth;
    position_t t_pos = engine.pos;
    position_hash_push(&t_pos, zobrist_compute(&t_pos));
    for (int i = 0; i < engine.pv_len[0]; ++i) {
        make_move(&t_pos, &engine.pv[0][i]);
        depth--;
    }
    tt_entry_t t_entry = tt_read(position_hash_peek(&t_pos));
    while (is_entry_valid(&t_entry, &t_pos, depth, -INFINITY, INFINITY)) {
        if (depth <= 0) break;
        make_move(&t_pos, &t_entry.best_move);
        print_move(&t_entry.best_move, " ");
        t_entry = tt_read(position_hash_peek(&t_pos));
        depth--;
    }
}

void print_score(int score) {
    if (score >= VALUE_MATE - MOVES_MAX) {
        int plies = VALUE_MATE - score;
        printf("score mate %d ", (plies + 1) / 2);
    }
    else if (score <= -(VALUE_MATE - MOVES_MAX)) {
        int plies = VALUE_MATE + score;
        printf("score mate %d ", -(plies / 2));
    }
    else {
        printf("score cp %d ", score);
    }
}

void engine_depth_log(int score, uint64_t time_ms) {
    uint64_t nps = time_ms > 0 ? (double)engine.nodes * 1000 / time_ms : 0;
    printf("info depth %d ",    engine.cur_depth);
    print_score(score);
    printf("nodes %lu ",        engine.nodes);
    printf("nps %lu ",          nps);
    printf("time %lu pv",       time_ms);
    for (int d = 0; d < engine.pv_len[0] && d < engine.cur_depth; ++d) { // Вывод PV
        print_move(&engine.pv[0][d], " ");
    }
    if (engine.pv_len[0] < engine.cur_depth) { // Fall back to TT if no PV
        dump_tt_pv();
    }
    putchar('\n');
    fflush(stdout);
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
        int score = negamax(&engine.pos, alpha, beta, engine.cur_depth, 0, &iter_best);
        if (score == VALUE_STOP) break;

        // Aspiration Window
        if (engine.cur_depth >= ENGINE_AW_DEPTH)
        {
            if (score <= alpha) {
                alpha -= ENGINE_AW_MISS;
                engine.cur_depth--;
                continue;
            }
            if (score >= beta) {
                beta += ENGINE_AW_MISS;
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
        engine_depth_log(score, time_ms);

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