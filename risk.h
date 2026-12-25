/* Shared by the serial and MPI versions, so both do exactly the same maths. */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#define MAXA 20
#define BINS 400000
typedef struct { int n, days; long long paths; uint64_t seed;
                 double value, conf, w[MAXA], mu[MAXA], sig[MAXA]; } Cfg;

/* SplitMix64: turns a counter into a random-looking number. */
static uint64_t mix(uint64_t z) {
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}
static double uniform(uint64_t seed, uint64_t k) {      /* in (0,1) */
    return ((mix(seed + k * 0x9E3779B97F4A7C15ULL) >> 11) + 0.5) / 9007199254740992.0;
}
/* Loss of one possible future. Path i owns its own counters, so no streams overlap. */
static double path_loss(const Cfg *c, long long i) {
    double T = c->days / 252.0, end = 0;
    for (int a = 0; a < c->n; a++) {
        uint64_t k = (uint64_t)i * 2 * c->n + 2 * a;
        double z = sqrt(-2 * log(uniform(c->seed, k + 1))) *
                   cos(6.283185307179586 * uniform(c->seed, k + 2));   /* Box-Muller */
        double s = c->sig[a];
        end += c->value * c->w[a] * exp((c->mu[a] - s * s / 2) * T + s * sqrt(T) * z);
    }
    return c->value - end;
}
/* Histogram covers losses from -3V to +V. */
static int bin_of(const Cfg *c, double loss) {
    int b = (int)((loss + 3 * c->value) / (4 * c->value) * BINS);
    return b < 0 ? 0 : b >= BINS ? BINS - 1 : b;
}
static double bin_mid(const Cfg *c, int b) { return -3 * c->value + (b + 0.5) * 4 * c->value / BINS; }

/* usage: paths value days confidence seed  then  weight mu sigma  per asset */
static int parse(Cfg *c, int argc, char **argv) {
    if (argc < 9 || (argc - 6) % 3 || (argc - 6) / 3 > MAXA) return 0;
    c->paths = atoll(argv[1]); c->value = atof(argv[2]); c->days = atoi(argv[3]);
    c->conf = atof(argv[4]); c->seed = strtoull(argv[5], 0, 10); c->n = (argc - 6) / 3;
    double total = 0;
    for (int a = 0; a < c->n; a++) {
        c->w[a] = atof(argv[6 + 3 * a]); c->mu[a] = atof(argv[7 + 3 * a]); c->sig[a] = atof(argv[8 + 3 * a]);
        if (c->w[a] < 0 || c->sig[a] < 0) return 0;
        total += c->w[a];
    }
    return c->paths > 0 && c->paths <= 100000000 && c->value > 0 && c->value <= 1e8 &&
           c->days > 0 && c->conf > 0 && c->conf < 1 && fabs(total - 1) < 1e-6;
}
/* sum is in whole cents (integers), so adding order can never change it. */
static void report(const Cfg *c, long long sum, double sq, const long long *h, int procs, double secs) {
    double N = c->paths, mean = sum / 100.0 / N;
    double sd = sqrt(fmax(0, sq / N - mean * mean));
    long long need = (long long)ceil(c->conf * N), seen = 0;
    int v = 0;
    while (v < BINS - 1 && (seen += h[v]) < need) v++;
    double tail = 0; long long tn = 0;
    for (int b = v; b < BINS; b++) { tail += bin_mid(c, b) * h[b]; tn += h[b]; }
    printf("{\"mean\":%.4f,\"ci\":%.4f,\"var\":%.2f,\"es\":%.2f,\"procs\":%d,\"seconds\":%.4f,",
           mean, 1.96 * sd / sqrt(N), bin_mid(c, v), tail / tn, procs, secs);
    /* 40 bars for the chart, from -V to +V */
    long long bars[40] = {0};
    for (int b = 0; b < BINS; b++) {
        int j = (int)floor((bin_mid(c, b) + c->value) / (2 * c->value) * 40);
        bars[j < 0 ? 0 : j > 39 ? 39 : j] += h[b];
    }
    printf("\"hist\":[");
    for (int j = 0; j < 40; j++) printf("%s%lld", j ? "," : "", bars[j]);
    printf("]}\n");
}
