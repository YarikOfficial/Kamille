#include <math.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <threads.h>
#include <stdlib.h>

#include "engine.h"

#include "move_generator.h"
#include "make_move.h"
#include "evaluate.h"
#include "position.h"
#include "zobrist.h"
#include "fen.h"
#include "search.h"

engine_t engine;

static void calc_time_budget(search_t *search)
{
    if (engine.movetime) {
        search->time_budget = engine.movetime;
        return;
    }

    bool white = is_white_move(&engine.pos);

    uint64_t time_limit = white ? engine.wtime : engine.btime;
    if (time_limit == 0) { search->time_budget = 0; return; }
    uint64_t time_inc = white ? engine.winc : engine.binc;

    uint64_t moves_left = engine.movestogo != 0 ? engine.movestogo : 30;
    uint64_t time_budget = time_limit / moves_left;
    if (time_limit <= 200)        time_budget += time_limit / 5;
    else if (time_limit <= 1000)  time_budget += time_limit / 15;
    else if (time_limit <= 3000)  time_budget += time_limit / 30;
    time_budget += time_inc;
    
    uint64_t cap = time_limit / 2;
    if (time_budget > cap)  time_budget = cap;

    if (time_budget == 0) time_budget = 1;

    search->time_budget = time_budget;
}

static void dump_tt_pv(search_t *search) {
    int depth = search->cur_depth;
    position_t t_pos = engine.pos;
    position_hash_push(&t_pos, zobrist_compute(&t_pos));
    for (int i = 0; i < search->pv_len[0]; ++i) {
        make_move(&t_pos, &search->pv[0][i]);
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

static void print_score(int score) {
    if (score >= VALUE_MATE - SEARCH_DEPTH_MAX) {
        int plies = VALUE_MATE - score;
        printf("score mate %d ", (plies + 1) / 2);
    }
    else if (score <= -(VALUE_MATE - SEARCH_DEPTH_MAX)) {
        int plies = VALUE_MATE + score;
        printf("score mate %d ", -(plies / 2));
    }
    else {
        printf("score cp %d ", score);
    }
}

static void engine_depth_log(search_t *search, int score, uint64_t time_ms) {
    uint64_t nps = time_ms > 0 ? (double)engine.nodes * 1000 / time_ms : 0;
    printf("info depth %d ",    search->cur_depth);
    print_score(score);
    printf("nodes %lu ",        engine.nodes);
    printf("nps %lu ",          nps);
    printf("time %lu pv",       time_ms);
    for (int ply = 0; ply < search->pv_len[0] && ply < search->cur_depth; ++ply) { // Вывод PV
        print_move(&search->pv[0][ply], " ");
    }
    putchar('\n');
    fflush(stdout);
}

void engine_search() {
    engine.start_time = get_time_ms();
    // Объявляем поиск
    search_t search = {};
    calc_time_budget(&search);

    // Aspiration Window
    int alpha = -VALUE_INFINITE;
    int beta = VALUE_INFINITE;

    // Итеративное углубление
    move_t best = MOVE_NONE;
    for (search.cur_depth = 1; search.cur_depth <= engine.depth; ++search.cur_depth) {
        search.best = MOVE_NONE;
        search.nodes = 0;

        // Ищем лучший ход
        int score = negamax(&search, &engine.pos, alpha, beta, search.cur_depth, 0);
        // Если внутри Aspiration Window
        if (score > alpha && score < beta) {
            // Не нашли ходов
            if (match_move(&search.best, &MOVE_NONE)) { engine_error("Couldn't find any moves"); return; }
            // Обновляем лучший ход
            best = search.best;
        }
        // Выходим по времени
        if (engine.stopping) break;

        // Aspiration Window
        if (search.cur_depth >= AW_DEPTH)
        {
            if (score <= alpha) {
                alpha -= AW_MISS;
                search.cur_depth--;
                continue;
            }
            if (score >= beta) {
                beta += AW_MISS;
                search.cur_depth--;
                continue;
            }
            alpha = score - AW_WIDTH;
            beta = score + AW_WIDTH;
        }

        // Аккумулируем узлы
        engine.nodes += search.nodes;
        // Лог
        uint64_t time_ms = get_time_ms() - engine.start_time;
        engine_depth_log(&search, score, time_ms);

        // Нашли мат
        if (abs(score) >= VALUE_MATE - SEARCH_DEPTH_MAX) break;

        // Мягкий лимит по времени
        if (search.time_budget != 0 && time_ms > search.time_budget * SEARCH_TIME_SOFT_LIM)
            break;
    }

    println_move(&best, "bestmove ");
}

int engine_routine(void *arg) {
    (void)arg;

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

static void engine_init_lookup()
{
    // Формулы Late Move Reductions
    engine.lmrTable[0][0] = 0;
    engine.lmrTable[0][1] = 0;
    engine.lmrTable[1][0] = 0;
    for (int d = 1; d <= engine.depth; ++d) {
    for (int m = 1; m < MOVES_MAX; ++m) {
        // Чем дальше в очереди и раньше в поиске ход, тем больше урезаем
        engine.lmrTable[d][m] = (double)0.99 + log(d) * log(m) / 3.14;
    }}

    // Attacks
    static const direction_t dirs_king[8] = {-9, -8, -7, -1, 1, 7, 8, 9};
    static const direction_t dirs_knight[8] = {-17, -15, -10, -6, 6, 10, 15, 17};
    static const direction_t dirs_bishop[4] = {-9, -7, 7, 9};
    static const direction_t dirs_rook[4] = {-8, -1, 1, 8};

    // Пешки
    for (square_t sq = SQ_A1; sq <= SQ_H8; ++sq) {
        bb_t bb = square_bb(sq);
        bb_t nw = bb + NORTH_WEST;
        bb_t ne = bb + NORTH_EAST;
        bb_t sw = bb + SOUTH_WEST;
        bb_t se = bb + SOUTH_EAST;

        if (is_square_valid(nw) && dist_square(sq, nw) == 1)
            bb_set(&engine.attacks_pawn[WHITE][sq], nw);
        if (is_square_valid(ne) && dist_square(sq, ne) == 1)
            bb_set(&engine.attacks_pawn[WHITE][sq], ne);
        if (is_square_valid(sw) && dist_square(sq, sw) == 1)
            bb_set(&engine.attacks_pawn[BLACK][sq], sw);
        if (is_square_valid(se) && dist_square(sq, se) == 1)
            bb_set(&engine.attacks_pawn[BLACK][sq], se);
    }
    for (square_t sq = SQ_A1; sq <= SQ_H8; ++sq) {
        // Король и конь
        for (int i = 0; i < 8; ++i) {
            const square_t knight_to = sq + dirs_knight[i];
            const square_t king_to = sq + dirs_king[i];
            if (is_square_valid(knight_to) && dist_square(sq, knight_to) == 2) 
                bb_set(&engine.attacks[KNIGHT][sq], knight_to);
            if (is_square_valid(king_to) && dist_square(sq, king_to) == 1) 
                bb_set(&engine.attacks[KING][sq], king_to);
        }
        // Скользящие
        for (int i = 0; i < 4; ++i) {
            const square_t rook_to = sq + dirs_rook[i];
            const square_t bishop_to = sq + dirs_bishop[i];
            if (is_square_valid(rook_to) && dist_square(sq, rook_to) == 1) 
                bb_set(&engine.attacks[ROOK][sq], rook_to);
            if (is_square_valid(bishop_to) && dist_square(sq, bishop_to) == 1) 
                bb_set(&engine.attacks[BISHOP][sq], bishop_to);
        }
    }
    for (square_t sq = SQ_A1; sq <= SQ_H8; ++sq) {
        engine.attacks[QUEEN][sq] = engine.attacks[ROOK][sq] | engine.attacks[BISHOP][sq];
    }
}

void engine_start() {
    if (engine.status != ENGINE_INACTIVE) return;

    // Генерируем хеш ключи для фигур
    zobrist_generate_keys();

    // Устанавливаем дефолтную позицию
    engine.depth = SEARCH_DEPTH_MAX;
    position_set_fen(&engine.pos, FEN_STARTPOS);

    // Инициализируем константы
    engine_init_lookup();

    engine.status = ENGINE_WAITING;

    // Создаем поток
    if (thrd_create(&engine.thread, engine_routine, NULL) != thrd_success)
        engine_error("failed to start a thread");
}

void engine_go(uint64_t wtime, uint64_t winc, uint64_t btime, uint64_t binc, 
               uint64_t movestogo, uint64_t depth, uint64_t movetime) {
    if (engine.status != ENGINE_WAITING) return;

    engine.wtime = wtime;
    engine.winc = winc;
    engine.btime = btime;
    engine.binc = binc;
    engine.movestogo = movestogo;
    engine.nodes = 0;
    if (depth) engine.depth = depth > SEARCH_DEPTH_MAX ? SEARCH_DEPTH_MAX : depth;
    engine.movetime = movetime;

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
    engine_init_lookup();
}