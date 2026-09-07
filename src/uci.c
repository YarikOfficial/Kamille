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
        uci_poll();

        if (search_running) {
            move_t best_move = search(pos, 3);
            printf("Best move: %c%d - %c%d\n", best_move.from.file + 'a', best_move.from.rank + 1,
                                      best_move.to.file + 'a', best_move.to.rank + 1);
        }
    }
}

void uci_poll() {
    char command[COMMAND_LIMIT];
    scanf("%s", &command);

    if (strcmp(command, "quit") == 0)                uci_quit();
    else if (strcmp(command, "uci") == 0)            uci_uci();
    else if (strcmp(command, "ucinewgame") == 0)     uci_newgame();
    else if (strcmp(command, "isready") == 0)        uci_isready();
    else if (strcmp(command, "setoption") == 0)      uci_setoption();
    else if (strcmp(command, "position") == 0)       uci_position();
    else if (strcmp(command, "go") == 0)             uci_go();
    else if (strcmp(command, "stop") == 0)           uci_stop();
    else if (strcmp(command, "ponderhit") == 0)      uci_ponderhit();
}

void uci_quit() {
    uci_repl_running = false;
}

void uci_uci() {
    puts("uciok");
}

void uci_newgame() {

}

void uci_isready() {
    puts("readyok");
}

void uci_setoption() {

}

void uci_position() {

}

void uci_go() {
    search_running = true;
}

void uci_stop() {
    search_running = false;
}

void uci_ponderhit() {

}