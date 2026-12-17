#include "engine.h"
#include "uci.h"
#include "profile.h"

#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    engine_start();
    engine_set_depth(15);
    uci_repl();

    uint64_t n = ticks_to_ms() * 1000;

    const size_t perf_count = 100;
    double t[perf_count];
    double total = 0;
    printf("RESULTS:\n");
    for (int i = 0; i <= perf_count; ++i)
    {
        t[i] = (double)logs.total[i] / n;
        if (i <= 8) total += t[i];        // !!!CAREFUL FILTER
    }
    for (int i = 0; i <= perf_count; ++i)
    {
        double per = t[i] / total * 100; // !!!CAREFUL FILTER
        if (per < 0.5) continue;
        printf("%10.2f%% (%.4f s) takes (%d)%s\n", per, t[i], i, logs.name[i]);
    }
    fflush(stdout);

    return 0;
}