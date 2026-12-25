#include <mpi.h>
#include "risk.h"
int main(int argc, char **argv) {
    int rank, size, ok = 0;
    Cfg c;
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    /* 1. Rank 0 reads the input and broadcasts it to everyone. */
    if (rank == 0) ok = parse(&c, argc, argv);
    MPI_Bcast(&ok, 1, MPI_INT, 0, MPI_COMM_WORLD);
    if (!ok) { if (rank == 0) fprintf(stderr, "Invalid input\n"); MPI_Finalize(); return 1; }
    MPI_Bcast(&c, sizeof c, MPI_BYTE, 0, MPI_COMM_WORLD);

    MPI_Barrier(MPI_COMM_WORLD);
    double t0 = MPI_Wtime();

    /* 2. Each process takes its own block of paths. */
    long long first = c.paths * rank / size, last = c.paths * (rank + 1) / size;
    long long *h = calloc(BINS, sizeof *h), *H = calloc(BINS, sizeof *H), sum = 0, SUM = 0;
    double sq = 0, SQ = 0;
    for (long long i = first; i < last; i++) {
        double L = path_loss(&c, i);
        sum += llround(L * 100); sq += L * L; h[bin_of(&c, L)]++;
    }

    /* 3. Combine on rank 0 with non-blocking reductions. */
    MPI_Request req[3];
    MPI_Ireduce(&sum, &SUM, 1, MPI_LONG_LONG, MPI_SUM, 0, MPI_COMM_WORLD, &req[0]);
    MPI_Ireduce(&sq, &SQ, 1, MPI_DOUBLE, MPI_SUM, 0, MPI_COMM_WORLD, &req[1]);
    MPI_Ireduce(h, H, BINS, MPI_LONG_LONG, MPI_SUM, 0, MPI_COMM_WORLD, &req[2]);
    MPI_Waitall(3, req, MPI_STATUSES_IGNORE);

    if (rank == 0) report(&c, SUM, SQ, H, size, MPI_Wtime() - t0);
    free(h); free(H);
    MPI_Finalize();
    return 0;
}
