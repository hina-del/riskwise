#include <time.h>
#include "risk.h"
int main(int argc, char **argv) {
    Cfg c;
    if (!parse(&c, argc, argv)) { fprintf(stderr, "Invalid input\n"); return 1; }
    long long *h = calloc(BINS, sizeof *h), sum = 0;
    double sq = 0;
    struct timespec a, b;
    clock_gettime(CLOCK_MONOTONIC, &a);
    for (long long i = 0; i < c.paths; i++) {
        double L = path_loss(&c, i);
        sum += llround(L * 100); sq += L * L; h[bin_of(&c, L)]++;
    }
    clock_gettime(CLOCK_MONOTONIC, &b);
    report(&c, sum, sq, h, 1, b.tv_sec - a.tv_sec + (b.tv_nsec - a.tv_nsec) / 1e9);
    free(h);
    return 0;
}
