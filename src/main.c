#include "engine.h"
#include "uci.h"

int main(void) {
    engine_start();

    uci_repl();

    return 0;
}