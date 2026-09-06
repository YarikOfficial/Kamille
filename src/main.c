#include <stdio.h>

#include "position.h"
#include "uci.h"

int main() {
    position_t pos;

    position_init(&pos);

    uci_repl(&pos);

    return 0;
}