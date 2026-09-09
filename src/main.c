#include "position.h"
#include "uci.h"

int main() {
    position_t pos;

    position_set_fen(&pos, FEN_STARTPOS);

    uci_repl(&pos);

    return 0;
}