#include "uci.h"
#include "position.h"
#include "move_generator.h"
#include "make_move.h"
#include "engine.h"
#include "fen.h"

#include <string.h>
#include <stdio.h>
#include <stdlib.h>

bool uci_repl_running = false;

static void uci_poll() {
    char input[COMMAND_LIMIT];

    if (fgets(input, COMMAND_LIMIT, stdin) == NULL) {
        uci_repl_running = false;
        return;
    }
    input[COMMAND_LIMIT - 1] = '\0';

    // Команда
    char *cmd = strtok(input, UCI_INPUT_DELIM);
    if (cmd == NULL) return;

    if (strcmp(cmd, "quit") == 0)                uci_quit();
    else if (strcmp(cmd, "uci") == 0)            uci_uci();
    else if (strcmp(cmd, "ucinewgame") == 0)     uci_newgame();
    else if (strcmp(cmd, "isready") == 0)        uci_isready();
    else if (strcmp(cmd, "setoption") == 0)      uci_setoption();
    else if (strcmp(cmd, "position") == 0)       uci_position();
    else if (strcmp(cmd, "go") == 0)             uci_go();
    else if (strcmp(cmd, "stop") == 0)           uci_stop();
    else if (strcmp(cmd, "ponderhit") == 0)      uci_ponderhit();
}

void uci_repl() {
    uci_repl_running = true;

    while (uci_repl_running) {
        uci_poll();
    }
}

void uci_quit() {
    engine_stop();
    uci_repl_running = false;
}

void uci_uci() {
    puts("id name Kamille "ENGINE_VER);
    puts("id author Yarik and Kris");
    puts("uciok");
    fflush(stdout);
}

void uci_newgame() {
    tt_reset();
}

void uci_isready() {
    puts("readyok");
    fflush(stdout);
}

void uci_setoption() {

}

void uci_parse_error(const char *msg) {
    fprintf(stderr, "UCI parse error: %s\n", msg);
}

void uci_position() {
    position_t pos;

    char *opt = strtok(NULL, UCI_INPUT_DELIM);
    if (opt == NULL) return;

    char *moves = NULL;

    if (strcmp(opt, "startpos") == 0) {
        // Установить стандартную позицию
        position_set_fen(&pos, FEN_STARTPOS);

        // Читаем аргумент moves
        moves = strtok(NULL, UCI_INPUT_DELIM);
        if (moves == NULL) return;
    }
    else if (strcmp(opt, "fen") == 0) {
        // Читаем FEN
        char *fen = strtok(NULL, "");
        if (fen == NULL) return;

        // Читаем аргумент moves
        moves = strstr(fen, "moves");
        if (moves != NULL) moves = strtok(moves, UCI_INPUT_DELIM);
        // Отделить moves от fen
        if (moves != NULL) *(moves - 1) = '\0';

        // Устанавливаем позицию из FEN
        position_set_fen(&pos, fen);
    }
    else {
        uci_parse_error("Invalid option.\nExpected: position [fen <fenstring> | startpos ] moves <move1> .... <movei>");
        return; // ERROR
    }

    // Делаем ходы из moves
    if (moves) {
        char *move_opt;
        while ((move_opt = strtok(NULL, UCI_INPUT_DELIM)) != NULL) {
            if (strlen(move_opt) < 4) {
                fen_parse_error("Invalid move");
                return;
            }
            square_t from = to_square(move_opt[1] - '1', move_opt[0] - 'a');
            square_t to = to_square(move_opt[3] - '1', move_opt[2] - 'a');

            piece_t piece = get_piece(&pos, from);
            piece_t capture = get_piece(&pos, to);

            piece_t promote_to = PIECE_NONE;
            if (strlen(move_opt) == 5) {
                promote_to = char_to_piece(move_opt[4]);
                if (is_white(piece)) promote_to = make_white(promote_to);
            }
            
            bool castle = false;
            if (piece == WHITE_KING && (to == POS_WHITE_KS_CASTLE_KING || to == POS_WHITE_QS_CASTLE_KING))
                castle = true;
            if (piece == BLACK_KING && (to == POS_BLACK_KS_CASTLE_KING || to == POS_BLACK_QS_CASTLE_KING))
                castle = true;
            move_t move = (move_t){
                from, to, piece, capture, promote_to, 
                castle, to == pos.flags.ep_target
            };

            make_move(&pos, &move);
        }
    }

    *engine_get_position() = pos;
}

int tok_to_num()
{
    char *tok = strtok(NULL, UCI_INPUT_DELIM);    
    if (tok == NULL) {
        uci_parse_error("Expected number after token");
        return 0;
    }
    for (char *it = tok; *it != '\0'; it++) {
        if (!is_digit(*it)) {
            uci_parse_error("Token is not a number");
            return 0;
        }
    }
    return atoll(tok);;
}

void uci_go() {
    char *opt = NULL;

    uint64_t wtime = 0, btime = 0;
    uint64_t winc  =  0, binc  =  0;
    uint64_t movestogo = 0;
    uint64_t depth = 0;
    uint64_t movetime = 0;
    while ((opt = strtok(NULL, UCI_INPUT_DELIM)) != NULL)
    {
        if (strcmp(opt, "wtime") == 0)
            wtime = tok_to_num();
        else if (strcmp(opt, "btime") == 0)
            btime = tok_to_num();
        else if (strcmp(opt, "winc") == 0)
            winc = tok_to_num();
        else if (strcmp(opt, "binc") == 0)
            binc = tok_to_num();
        else if (strcmp(opt, "movestogo") == 0)
            movestogo = tok_to_num();
        else if (strcmp(opt, "depth") == 0)
            depth = tok_to_num();
        else if (strcmp(opt, "movetime") == 0)
            movetime = tok_to_num();
    }

    engine_go(wtime, winc, btime, binc, movestogo, depth, movetime);
}

void uci_stop() {
    engine_stop();
}

void uci_ponderhit() {
}