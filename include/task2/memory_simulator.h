#ifndef TASK2_MEMORY_SIMULATOR_H
#define TASK2_MEMORY_SIMULATOR_H

#include <stddef.h>

typedef enum {
    ALG_FIFO,
    ALG_LRU,
    ALG_OPT
} replacement_algorithm_t;

typedef struct {
    replacement_algorithm_t algorithm;
    int hits;
    int faults;
    double hit_ratio;
    double miss_ratio;
} simulation_summary_t;

replacement_algorithm_t parse_algorithm(const char *name);
const char *algorithm_name(replacement_algorithm_t algorithm);
simulation_summary_t simulate_memory(const int *addresses, size_t count, int page_size, int frame_count, replacement_algorithm_t algorithm, int verbose);

#endif
