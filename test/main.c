#include "engine.h"
#include "uci.h"
#include <stdio.h>
#include "profile.h"

int main(void)
{
    engine_start();
    engine_set_depth(6);
    uci_repl();

    uint64_t n = ticks_to_ms() * 1000;

    printf("RESULTS:\n");
    for (int i = 0; i <= 12; ++i)
    {
        double t = (double)logs.total[i] / n;
        printf("%20.6f s takes %s\n", t, logs.name[i]);
    }
    fflush(stdout);

    return 0;
}