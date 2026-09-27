#include <position.h>
#include <search.h>
#include <limits.h>
#include <stdint.h>
#include <string.h>

#include "engine.h"

#include "move_generator.h"
#include "make_move.h"
#include "evaluate.h"
#include "position.h"
#include "zobrist.h"

static engine_t engine;

// Transposition Table
static tt_entry_t tt[TT_SIZE];

void tt_reset() {
    memset(tt, 0, sizeof(tt));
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

static bool is_entry_valid(tt_entry_t *entry, position_t *pos, int depth, int alpha, int beta) {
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

    for (int h = 2; h <= pos->flags.half_moves; h += 2) {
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

static void reorder_moves_capture(move_t move_buffer[], int move_count) {
    int capture_count = 0;
    if (is_move_capture(&move_buffer[0])) capture_count++;

    for (int m = 1; m < move_count; ++m) {
        move_t *move = &move_buffer[m];
        if (is_move_capture(move)) {
            move_t t = move_buffer[capture_count];
            move_buffer[capture_count] = move_buffer[m];
            move_buffer[m] = t;

            capture_count++;
        }
    }
}

static void reorder_moves_tt(move_t move_buffer[], int move_count, move_t best_move) {
    if (match_square(best_move.from, SQUARE_NONE)) return;

    for (int m = 1; m < move_count; ++m) {
        if (match_square(move_buffer[m].from, best_move.from) &&
            match_square(move_buffer[m].to, best_move.to) &&
            move_buffer[m].promote_to == best_move.promote_to)
        {
            move_t t = move_buffer[0];
            move_buffer[0] = move_buffer[m];
            move_buffer[m] = t;

            break;
        }
    }
}

static int quiescence(position_t *pos, int alpha, int beta) {
    if (engine.stopping) return VALUE_STOP;

    // Эта позиция
    int best_score = is_white_move(pos) ? evaluate(pos) : -evaluate(pos);
    if (best_score >= beta) return best_score;
    if (best_score > alpha) alpha = best_score;

    // Генерируем ходы
    move_t move_buffer[MOVE_BUFFER_LIMIT];
    int move_count = generate_volatile(pos, move_buffer);

    // Проверяем дочерние узлы
    for (int i = 0; i < move_count; ++i) {
        move_t *move = &move_buffer[i];

        position_flags_t old_flags = pos->flags;
        make_move(pos, move);
        int score = -quiescence(pos, -beta, -alpha);
        unmake_move(pos, old_flags, move);

        if (score > best_score) best_score = score;
        if (score > alpha) alpha = score;
        if (alpha >= beta) break;
    }

    return best_score;
}

static int negamax(position_t *pos, int depth, int alpha, int beta, move_t *return_best) {
    if (engine.stopping) return VALUE_STOP;

    // Генерируем ходы
    move_t move_buffer[MOVE_BUFFER_LIMIT];
    int move_count = generate_moves(pos, move_buffer);

    // Мат
    if (is_mate(pos, move_count)) {
        return -(VALUE_MATE + depth);
    }
    // Ничья
    if (is_draw(pos, move_count)) {
        return -VALUE_DRAW;
    }
    // Лист
    if (depth == 0) {
        return quiescence(pos, -beta, -alpha);
    }

    // Проверяем транспозиционную таблицу
    tt_entry_t entry = tt_read(position_hash_peek(pos));
    if (is_entry_valid(&entry, pos, depth, alpha, beta)) {
        if (return_best) *return_best = entry.best_move;
        return entry.score;
    }

    // Ставим взятия первыми
    reorder_moves_capture(move_buffer, move_count);

    // Ставим лучший из таблицы первым
    if (entry.hash == position_hash_peek(pos)) {
        reorder_moves_tt(move_buffer, move_count, entry.best_move);
    }

    // Проверяем дочерние узлы
    int og_alpha = alpha;
    int max_score = -VALUE_INFINITE;
    move_t best_move = (move_t){SQUARE_NONE, SQUARE_NONE};
    for (int i = 0; i < move_count; ++i) {
        move_t *move = &move_buffer[i];

        position_flags_t old_flags = pos->flags;
        make_move(pos, move);
        int score = -negamax(pos, depth - 1, -beta, -alpha, NULL);
        unmake_move(pos, old_flags, move);

        if (score > max_score) {
            max_score = score;
            best_move = *move;
        }
        if (score > alpha) alpha = score;
        if (alpha >= beta) break;
    }

    // Определяем тип оценки
    score_type_t score_type;
    if (max_score >= beta)          score_type = SCORE_LOWER;
    else if (max_score <= og_alpha) score_type = SCORE_UPPER;
    else                            score_type = SCORE_EXACT;

    // Возвращаем лучший результат
    if (return_best) *return_best = best_move;
    tt_write(position_hash_peek(pos), max_score, depth, best_move, score_type, pos->flags.half_moves);

    return max_score;
}

void engine_search() {
    move_t best_move = {SQUARE_NONE, SQUARE_NONE};
    for (int d = 1; d < engine.depth; ++d) {
        move_t iter_best = {SQUARE_NONE, SQUARE_NONE};

        int value = negamax(&engine.pos, d, -VALUE_INFINITE, VALUE_INFINITE, &iter_best);
        if (value == VALUE_STOP) break;

        best_move = iter_best;
    }

    if (match_square(best_move.to, SQUARE_NONE)) {
        engine_error("Couldn't find any moves");      
    }
    else {
        print_move(&best_move, "bestmove ");
        fflush(stdout);
    }
}

int engine_routine(void *arg) {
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

    zobrist_generate_keys();

    engine.status = ENGINE_WAITING;
    engine.depth = ENGINE_DEFAULT_DEPTH;
    position_set_fen(&engine.pos, FEN_STARTPOS);

    thrd_create(&engine.thread, engine_routine, NULL);
}

void engine_go() {
    if (engine.status != ENGINE_WAITING) return;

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