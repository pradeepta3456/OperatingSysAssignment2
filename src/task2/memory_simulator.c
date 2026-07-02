#include "task2/memory_simulator.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef UNIT_TEST
static const int default_addresses[] = {10, 120, 240, 10, 360, 120, 480, 10, 240, 600, 120, 240, 720, 10};
#endif

replacement_algorithm_t parse_algorithm(const char *name) {
    if (strcmp(name, "FIFO") == 0) {
        return ALG_FIFO;
    }
    if (strcmp(name, "LRU") == 0) {
        return ALG_LRU;
    }
    if (strcmp(name, "OPT") == 0) {
        return ALG_OPT;
    }
    fprintf(stderr, "unknown algorithm: %s\n", name);
    exit(EXIT_FAILURE);
}

const char *algorithm_name(replacement_algorithm_t algorithm) {
    switch (algorithm) {
        case ALG_FIFO:
            return "FIFO";
        case ALG_LRU:
            return "LRU";
        case ALG_OPT:
            return "OPT";
        default:
            return "UNKNOWN";
    }
}

static int contains_page(const int *frames, int frame_count, int page) {
    for (int i = 0; i < frame_count; i++) {
        if (frames[i] == page) {
            return i;
        }
    }
    return -1;
}

static int choose_victim(
    replacement_algorithm_t algorithm,
    const int *frames,
    int frame_count,
    const int *loaded_at,
    const int *last_used,
    const int *pages,
    size_t count,
    size_t next_index
) {
    int victim = 0;
    if (algorithm == ALG_FIFO) {
        for (int i = 1; i < frame_count; i++) {
            if (loaded_at[i] < loaded_at[victim]) {
                victim = i;
            }
        }
        return victim;
    }
    if (algorithm == ALG_LRU) {
        for (int i = 1; i < frame_count; i++) {
            if (last_used[i] < last_used[victim]) {
                victim = i;
            }
        }
        return victim;
    }

    int farthest_distance = -1;
    for (int i = 0; i < frame_count; i++) {
        int distance = 1000000;
        for (size_t j = next_index; j < count; j++) {
            if (pages[j] == frames[i]) {
                distance = (int)(j - next_index);
                break;
            }
        }
        if (distance > farthest_distance) {
            farthest_distance = distance;
            victim = i;
        }
    }
    return victim;
}

simulation_summary_t simulate_memory(const int *addresses, size_t count, int page_size, int frame_count, replacement_algorithm_t algorithm, int verbose) {
    if (page_size <= 0 || frame_count <= 0 || frame_count > 16) {
        fprintf(stderr, "invalid page size or frame count\n");
        exit(EXIT_FAILURE);
    }

    int *pages = calloc(count, sizeof(int));
    int *frames = malloc((size_t)frame_count * sizeof(int));
    int *loaded_at = calloc((size_t)frame_count, sizeof(int));
    int *last_used = calloc((size_t)frame_count, sizeof(int));
    if (pages == NULL || frames == NULL || loaded_at == NULL || last_used == NULL) {
        perror("memory allocation");
        exit(EXIT_FAILURE);
    }

    for (size_t i = 0; i < count; i++) {
        pages[i] = addresses[i] / page_size;
    }
    for (int i = 0; i < frame_count; i++) {
        frames[i] = -1;
    }

    int loaded_count = 0;
    int hits = 0;
    int faults = 0;

    if (verbose) {
        printf("algorithm=%s page_size=%d frames=%d\n", algorithm_name(algorithm), page_size, frame_count);
        printf("step address page result evicted frame_state\n");
    }

    for (size_t i = 0; i < count; i++) {
        int page = pages[i];
        int evicted = -1;
        int frame_index = contains_page(frames, frame_count, page);
        int was_hit = frame_index >= 0;
        if (was_hit) {
            hits++;
            last_used[frame_index] = (int)i + 1;
        } else {
            faults++;
            if (loaded_count < frame_count) {
                frame_index = loaded_count++;
            } else {
                frame_index = choose_victim(algorithm, frames, frame_count, loaded_at, last_used, pages, count, i + 1);
                evicted = frames[frame_index];
            }
            frames[frame_index] = page;
            loaded_at[frame_index] = (int)i + 1;
            last_used[frame_index] = (int)i + 1;
        }

        if (verbose) {
            printf("%4zu %7d %4d %-5s ", i + 1, addresses[i], page, was_hit ? "HIT" : "FAULT");
            if (evicted >= 0) {
                printf("%7d [", evicted);
            } else {
                printf("%7s [", "-");
            }
            for (int j = 0; j < frame_count; j++) {
                if (j > 0) {
                    printf(", ");
                }
                if (frames[j] < 0) {
                    printf("-");
                } else {
                    printf("%d", frames[j]);
                }
            }
            printf("]\n");
        }
    }

    simulation_summary_t summary = {
        algorithm,
        hits,
        faults,
        count == 0 ? 0.0 : (double)hits / (double)count,
        count == 0 ? 0.0 : (double)faults / (double)count
    };

    if (verbose) {
        printf("hits=%d\nfaults=%d\nhit_ratio=%.2f\nmiss_ratio=%.2f\n", summary.hits, summary.faults, summary.hit_ratio, summary.miss_ratio);
    }

    free(pages);
    free(frames);
    free(loaded_at);
    free(last_used);
    return summary;
}

#ifndef UNIT_TEST
static void compare_all(void) {
    replacement_algorithm_t algorithms[] = {ALG_FIFO, ALG_LRU, ALG_OPT};
    printf("Memory management comparison\n");
    for (size_t i = 0; i < 3; i++) {
        simulation_summary_t summary = simulate_memory(default_addresses, sizeof(default_addresses) / sizeof(default_addresses[0]), 100, 3, algorithms[i], 0);
        printf("%s hits=%d faults=%d hit_ratio=%.2f miss_ratio=%.2f\n",
               algorithm_name(algorithms[i]), summary.hits, summary.faults, summary.hit_ratio, summary.miss_ratio);
    }
}

int main(int argc, char **argv) {
    if (argc > 1 && strcmp(argv[1], "COMPARE") == 0) {
        compare_all();
        return EXIT_SUCCESS;
    }
    replacement_algorithm_t algorithm = argc > 1 ? parse_algorithm(argv[1]) : ALG_FIFO;
    simulate_memory(default_addresses, sizeof(default_addresses) / sizeof(default_addresses[0]), 100, 3, algorithm, 1);
    return EXIT_SUCCESS;
}
#endif
