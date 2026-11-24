#include "engine.h"
#include "uci.h"
#include <stdio.h>

int main(void)
{
    engine_start();

    engine_set_depth(6);

    uci_repl();

    uint64_t n = ticks_to_ms() * 1000;

    double time_check_s = (double)lv_total.time_check / n;
    double move_gen_s   = (double)lv_total.move_gen   / n;
    double mate_draw_s  = (double)lv_total.mate_draw  / n;
    double quiescence_s = (double)lv_total.quiescence / n;
    double tt_lookup_s  = (double)lv_total.tt_lookup  / n;
    double reorder_s    = (double)lv_total.reorder    / n;
    double recursion_s  = (double)lv_total.make_unmake  / n;
    double write_s      = (double)lv_total.write      / n;

    printf("RESULTS:\n");

    printf("%20.6f s takes Time check \n",        time_check_s);
    printf("%20.6f s takes Move generation \n",   move_gen_s);
    printf("%20.6f s takes Mate/Draw check \n",   mate_draw_s);
    printf("%20.6f s takes Quiescence search \n", quiescence_s);
    printf("%20.6f s takes TT lookup \n",         tt_lookup_s);
    printf("%20.6f s takes Reorder \n",           reorder_s);
    printf("%20.6f s takes Make/Unmake \n",       recursion_s);
    printf("%20.6f s takes Write \n",             write_s);
    fflush(stdout);

    return 0;
}