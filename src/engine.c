#include <position.h>
#include <search.h>
#include <pthread.h>
#include <limits.h>

#include "engine.h"

#include "move_generator.h"
#include "make_move.h"
#include "evaluate.h"
#include "position.h"
#include "zobrist.h"

static engine_t engine;

// Transposition Table
static tt_entry_t tt[TT_SIZE];

static tt_entry_t tt_read(zhash_t hash) {
    return tt[hash & TT_MASK];
}

static void tt_write(zhash_t hash, int score, int depth, move_t best_move) {
    tt_entry_t entry = {
        .hash = hash,
        .score = score,
        .depth = depth,
        .best_move = best_move
    };
    tt[hash & TT_MASK] = entry;
}

static int negamax(position_t *pos, int depth, move_t *return_best) {
    if (engine.stopping)
        return VALUE_STOP;

    tt_entry_t entry = tt_read(pos->hash);
    if (entry.hash == pos->hash && entry.depth >= depth) 
        return entry.score;


    move_t move_buffer[MOVE_BUFFER_LIMIT];
    int move_count = generate_moves(pos, move_buffer);

    if (move_count == 0) {
        if (is_king_in_check(pos, side_to_move(pos))) {
            return -(VALUE_MATE + depth);
        }
        else {
            return -VALUE_STALEMATE;
        }
    }

    // TODO: Правило трех повторений

    if (pos->flags.half_moves >= 100) {
        return VALUE_STALEMATE;
    }

    if (depth == 0) {
        return is_white_move(pos) ? evaluate(pos) : -evaluate(pos);
    }

    int max_score = INT_MIN;
    move_t *best_move = NULL;
    for (int i = 0; i < move_count; ++i) {
        move_t *move = &move_buffer[i];

        position_flags_t old_flags = pos->flags;
        make_move(pos, move);

        int score = -negamax(pos, depth - 1, NULL);

        unmake_move(pos, old_flags, move);


        if (score > max_score) {
            max_score = score;
            best_move = move;
        }
    }

    if (return_best) *return_best = *best_move;
    tt_write(pos->hash, max_score, depth, *best_move);
    return max_score;
}

void engine_search() {
    move_t best_move = {SQUARE_NONE, SQUARE_NONE};
    for (int d = 0; d < engine.depth; ++d) {
        move_t iter_best = {SQUARE_NONE, SQUARE_NONE};

        int value = negamax(&engine.pos, d, &iter_best);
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

void* engine_routine(void *arg) {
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

    return NULL;
}

void engine_start() {
    if (engine.status != ENGINE_INACTIVE) return;

    zobrist_generate_keys();

    engine.status = ENGINE_WAITING;
    engine.depth = ENGINE_DEFAULT_DEPTH;
    position_set_fen(&engine.pos, FEN_STARTPOS);

    pthread_create(&engine.thread, NULL, engine_routine, NULL);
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