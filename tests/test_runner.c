#include "task2/memory_simulator.h"

#include <stdio.h>
#include <stdlib.h>

static void assert_int(const char *name, int expected, int actual) {
    if (expected != actual) {
        fprintf(stderr, "FAIL %s expected=%d actual=%d\n", name, expected, actual);
        exit(EXIT_FAILURE);
    }
    printf("PASS %s=%d\n", name, actual);
}

int main(void) {
    const int addresses[] = {10, 120, 240, 10, 360, 120, 480, 10, 240, 600, 120, 240, 720, 10};
    size_t count = sizeof(addresses) / sizeof(addresses[0]);
    simulation_summary_t fifo = simulate_memory(addresses, count, 100, 3, ALG_FIFO, 0);
    simulation_summary_t lru = simulate_memory(addresses, count, 100, 3, ALG_LRU, 0);
    simulation_summary_t opt = simulate_memory(addresses, count, 100, 3, ALG_OPT, 0);

    assert_int("fifo_faults", 11, fifo.faults);
    assert_int("lru_faults", 12, lru.faults);
    assert_int("opt_faults", 9, opt.faults);
    if (opt.faults > fifo.faults || opt.faults > lru.faults) {
        fprintf(stderr, "FAIL OPT should not be worse for this known reference string\n");
        return EXIT_FAILURE;
    }
    printf("All tests passed\n");
    return EXIT_SUCCESS;
}
