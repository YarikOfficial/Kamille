#include "position.h"
#include "uci.h"

int main() {
    position_t pos;

    position_set_fen(&pos, POSITION_STARTPOS_FEN);

    uci_repl(&pos);

    return 0;
}