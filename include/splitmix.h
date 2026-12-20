#pragma once

#include <stdint.h>

void splitmix_srand(uint64_t seed);
uint64_t splitmix_rand();