#include "position.h"
#include "string.h"
#include "stdio.h"

#include "uci.h"
#include "search.h"
#include "move_generator.h"

void engine_error(const char *msg) {
    fprintf(stderr, "Engine error: %s\n", msg);
}

bool uci_repl_running = false;
bool search_running = false;

void uci_repl(position_t *pos) {
    uci_repl_running = true;

    while (uci_repl_running) {
        uci_poll(pos);

        if (search_running) {
            move_t best_move = search(pos, 3);

            if (match_square(best_move.to, SQUARE_NONE)) {
                engine_error("Couldn't find any moves");      
                search_running = false;
                break;
            }

            print_move(&best_move, "bestmove ");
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
    if (cmd == NULL) return;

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

void uci_parse_error(const char *msg) {
    fprintf(stderr, "UCI parse error: %s\n", msg);
}

void uci_position(position_t *pos) {
    char *opt = strtok(NULL, UCI_INPUT_DELIM);
    if (opt == NULL) return;

    char *moves = NULL;

    if (strcmp(opt, "startpos") == 0) {
        // Установить стандартную позицию
        position_set_fen(pos, FEN_STARTPOS);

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
        position_set_fen(pos, fen);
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
            square_t from = {.rank = move_opt[1] - '1', .file = move_opt[0] - 'a'};
            square_t to = {.rank = move_opt[3] - '1', .file = move_opt[2] - 'a'};

            piece_t piece = get_piece(pos, from);
            piece_t capture = get_piece(pos, to);

            piece_t promote_to = strlen(move_opt) == 5 
                                ? type(char_to_piece(move_opt[4])) * color(piece)
                                : PIECE_NONE;
            
            move_t move = generate_move(pos, from, to, piece, capture, promote_to);

            make_move(pos, &move);
        }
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