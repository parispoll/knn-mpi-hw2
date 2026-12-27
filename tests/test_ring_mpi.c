#include "knn_ring.h"
#include "knn_symmetric.h"
#include "knn_travel.h"
#include "partition.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

/* Integer coordinates give exactly representable distances in these tests.
 * Points 0 and 1 coincide, testing exclusion by ID rather than coordinates. */
static double coordinate(int64_t i, int64_t t) {
    if (i == 1) i = 0;
    return (double)((i*17 + t*13 + i*t) % 97);
}

int main(int argc, char **argv) {
    int provided, rank, p;
    MPI_Init_thread(&argc, &argv, MPI_THREAD_MULTIPLE, &provided);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &p);
    int n = argc > 1 ? atoi(argv[1]) : 17;
    int d = argc > 2 ? atoi(argv[2]) : 2;
    int k = argc > 3 ? atoi(argv[3]) : 10;
    int part = argc > 4 ? atoi(argv[4]) : 1;
    if (argc > 5 || n < 2 || n > 4096 || d < 1 || d > 64 || k < 1 || k >= n ||
        (part < 1 || part > 3) || (part >= 2 && k != KNN_K))
        MPI_Abort(MPI_COMM_WORLD, 1);
    PointShare own = {0, 0};
    point_share(n, rank, p, &own);
    size_t m = (size_t)own.count;
    double *x = malloc((m ? m : 1) * (size_t)d * sizeof *x);
    Neighbor *best = malloc((m ? m : 1) * (size_t)k * sizeof *best);
    if (!x || !best) MPI_Abort(MPI_COMM_WORLD, 3);
    for (size_t i = 0; i < m; ++i)
        for (int t = 0; t < d; ++t) x[i*d+t] = coordinate(own.first + (int64_t)i, t);
    RingStats stats;
    SymmetricStats symmetric_stats = {0};
    int status = part == 1
        ? knn_ring(x, n, d, k, best, MPI_COMM_WORLD, &stats)
        : part == 2 ? knn_symmetric(x, n, d, best, MPI_COMM_WORLD, &symmetric_stats)
                    : knn_travel(x, n, d, best, MPI_COMM_WORLD, &symmetric_stats);
    if (status) MPI_Abort(MPI_COMM_WORLD, 4);
    uint64_t pairs = 0;
    MPI_Reduce(&symmetric_stats.pairs, &pairs, 1, MPI_UINT64_T, MPI_SUM, 0, MPI_COMM_WORLD);

    /* Gathering all results is ONLY for this small validation program. */
    int *counts = malloc((size_t)p * sizeof *counts);
    int *offsets = malloc((size_t)p * sizeof *offsets);
    Neighbor *all = rank == 0 ? malloc((size_t)n*k*sizeof *all) : NULL;
    if (!counts || !offsets || (rank == 0 && !all)) MPI_Abort(MPI_COMM_WORLD, 3);
    for (int r = 0; r < p; ++r) {
        PointShare s = {0, 0};
        point_share(n, r, p, &s);
        counts[r] = (int)(s.count*k*(int64_t)sizeof *best);
        offsets[r] = (int)(s.first*k*(int64_t)sizeof *best);
    }
    MPI_Gatherv(best, counts[rank], MPI_BYTE, all, counts, offsets, MPI_BYTE, 0, MPI_COMM_WORLD);
    int valid = 1;
    if (rank == 0) {
        if (part >= 2 && pairs != (uint64_t)n*(n-1)/2) valid = 0;
        double *full_x = malloc((size_t)n*d*sizeof *full_x);
        Neighbor *reference = malloc((size_t)n*k*sizeof *reference);
        if (!full_x || !reference) MPI_Abort(MPI_COMM_WORLD, 3);
        for (int i = 0; i < n; ++i)
            for (int t = 0; t < d; ++t) full_x[i*d+t] = coordinate(i, t);
        if (knn_serial(full_x, (size_t)n, (size_t)d, (size_t)k, reference)) valid = 0;
        for (int i = 0; i < n*k; ++i)
            if (all[i].index != reference[i].index || all[i].distance2 != reference[i].distance2)
                valid = 0;
        printf("%s: part %d vs serial, n=%d d=%d k=%d p=%d; MPI thread level=%d\n",
               valid ? "PASS" : "FAIL", part, n, d, k, p, provided);
        if (part >= 2) printf("Pairs computed: %llu; expected: %llu\n",
            (unsigned long long)pairs, (unsigned long long)((uint64_t)n*(n-1)/2));
        free(full_x);
        free(reference);
    }
    MPI_Bcast(&valid, 1, MPI_INT, 0, MPI_COMM_WORLD);
    free(x); free(best); free(all); free(counts); free(offsets);
    MPI_Finalize();
    return valid ? 0 : 1;
}
