#include "splitmix.h"

#include <stdint.h>

static uint64_t splitmix_state;

void splitmix_srand(uint64_t seed) {
    splitmix_state = (seed == 0) ? 5489ULL : seed;
}

uint64_t splitmix_rand() {
    splitmix_state += 0x9e3779b97f4a7c15;

    uint64_t z = splitmix_state;
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9;
    z = (z ^ (z >> 27)) * 0x94d049bb133111eb;
    return z ^ (z >> 31);
}