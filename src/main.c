#include "engine.h"
#include "uci.h"

int main() {
    engine_start();

    uci_repl();

    return 0;
}