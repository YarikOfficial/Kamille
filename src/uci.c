#include "string.h"
#include "stdio.h"

#include "uci.h"
#include "search.h"

#define COMMAND_LIMIT 256

bool uci_repl_running = false;
bool search_running = false;

void uci_repl(position_t *pos) {
    uci_repl_running = true;

    while (uci_repl_running) {
        uci_poll(pos);

        if (search_running) {
            move_t best_move = search(pos, 3);
            printf("bestmove %c%d%c%d\n", best_move.from.file + 'a', best_move.from.rank + 1,
                                      best_move.to.file + 'a', best_move.to.rank + 1);
            fflush(stdout);
            search_running = false; // TEMP
        }
    }
}

void uci_poll(position_t *pos) {
    char input[COMMAND_LIMIT];

    if (fgets(input, COMMAND_LIMIT, stdin) == NULL) {
        uci_repl_running = false;
        return;
    }
    input[COMMAND_LIMIT - 1] = '\0';

    // Команда
    char *cmd = strtok(input, UCI_INPUT_DELIM);

    if (strcmp(cmd, "quit") == 0)                uci_quit();
    else if (strcmp(cmd, "uci") == 0)            uci_uci();
    else if (strcmp(cmd, "ucinewgame") == 0)     uci_newgame();
    else if (strcmp(cmd, "isready") == 0)        uci_isready();
    else if (strcmp(cmd, "setoption") == 0)      uci_setoption();
    else if (strcmp(cmd, "position") == 0)       uci_position(pos);
    else if (strcmp(cmd, "go") == 0)             uci_go();
    else if (strcmp(cmd, "stop") == 0)           uci_stop();
    else if (strcmp(cmd, "ponderhit") == 0)      uci_ponderhit();
}

void uci_quit() {
    uci_repl_running = false;
}

void uci_uci() {
    puts("id name Kamille");
    puts("id author Yarik and Kris");
    puts("uciok");
    fflush(stdout);
}

void uci_newgame() {

}

void uci_isready() {
    puts("readyok");
    fflush(stdout);
}

void uci_setoption() {

}

void uci_position(position_t *pos) {
    char *opt = strtok(NULL, UCI_INPUT_DELIM);
    if (opt == NULL) return;

    if (strcmp(opt, "startpos") == 0) {
        position_set_fen(pos, FEN_STARTPOS);
    }
    else if (strcmp(opt, "fen") == 0) {
        char *fen = strtok(NULL, UCI_INPUT_DELIM);
        if (fen == NULL) return;
        position_set_fen(pos, fen);
    }
    else {
        return; // ERROR
    }

    opt = strtok(NULL, UCI_INPUT_DELIM);
    if (opt == NULL) return;
    printf("opt: %s\n", opt);

    if (strcmp(opt, "moves") == 0) {
        char *move_opt;
        while ((move_opt = strtok(NULL, UCI_INPUT_DELIM)) != NULL) {
            printf("%s\n", move_opt);
            square_t from = {.rank = move_opt[1] - 1, .file = move_opt[0] - 'a'};
            square_t to = {.rank = move_opt[3] - 1, .file = move_opt[2] - 'a'};
            move_t move = {
                .from = from,
                .to = to,
                .piece = get_piece(pos, from),
                .capture = get_piece(pos, to),
                .castle = false,
                .en_passant = false,
                .promote_to = PIECE_NONE
            };
            make_move(pos, &move);
        }
    }
    else {
        return; // ERROR
    }
}

void uci_go() {
    search_running = true;
}

void uci_stop() {
    search_running = false;
}

void uci_ponderhit() {

}