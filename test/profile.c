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
    uint64_t total_ticks = 0;
    uint64_t total_calls = 0;
    double total_per = 0;
    printf("RESULTS:\n");
    for (size_t i = 0; i < PROF_VAR_MAX; ++i) {
        total_ticks += logs.total[i];
        total_calls += logs.calls[i];
    }

    for (size_t i = 0; i < PROF_VAR_MAX; ++i) {
        if (logs.calls[i] == 0) continue;
        double t = (double)logs.total[i] / n;
        double per = total_ticks ? (double)logs.total[i] / total_ticks * 100 : 0;
        total_per += per;
        if (per < 0.5) continue;
        printf("%10.2f%% (%.4f s, %lu calls) takes (%zu)%s\n",
               per, t, logs.calls[i], i, logs.name[i]);
    }
    printf("%10.2f%% (%.4f s, %lu calls) takes (%zu)%s\n",
            total_per, (double)total_ticks / n, total_calls, 256UL, "Total");
    fflush(stdout);

    return 0;
}
