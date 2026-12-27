#include "partition.h"
#include "knnio.h"
#include <mpi.h>
#include <errno.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static int64_t positive_argument(const char *text, int rank) {
    char *end;
    errno = 0;
    intmax_t value = strtoimax(text, &end, 10);
    if (errno || end == text || *end || value <= 0 || value > INT64_MAX) {
        if (rank == 0) fprintf(stderr, "Invalid positive integer: %s\n", text);
        MPI_Abort(MPI_COMM_WORLD, 1);
        return 0;
    }
    return (int64_t)value;
}

int main(int argc, char **argv) {
    int rank, p, provided;
    MPI_Init_thread(&argc, &argv, MPI_THREAD_MULTIPLE, &provided);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &p);
    if (argc != 1 && argc != 3) {
        if (rank == 0) fprintf(stderr, "usage: distribute_mpi [n d]\n");
        MPI_Abort(MPI_COMM_WORLD, 1);
        return 1;
    }
    int64_t n = argc == 3 ? positive_argument(argv[1], rank) : 17;
    int64_t d = argc == 3 ? positive_argument(argv[2], rank) : 2;
    PointShare share = {0, 0};
    if (point_share(n, rank, p, &share)) MPI_Abort(MPI_COMM_WORLD, 2);
    if (share.count && (uint64_t)d > SIZE_MAX / sizeof(double) / (uint64_t)share.count)
        MPI_Abort(MPI_COMM_WORLD, 3);

    /* Each rank generates only its own coordinates from the official generator.
     * There is no full data array on rank 0, and no Scatter is necessary. */
    double *local_x = share.count
        ? personal_share(11209, n, d, share.first, share.count) : NULL;
    if (share.count && !local_x) MPI_Abort(MPI_COMM_WORLD, 3);

    int64_t local_range[2] = {share.first, share.count};
    int64_t *ranges = rank == 0 ? malloc((size_t)p * 2 * sizeof *ranges) : NULL;
    if (rank == 0 && !ranges) MPI_Abort(MPI_COMM_WORLD, 3);
    MPI_Gather(local_range, 2, MPI_INT64_T, ranges, 2, MPI_INT64_T,
               0, MPI_COMM_WORLD);

    double local_sum = 0.0, total_sum = 0.0;
    for (int64_t i = 0; i < share.count; ++i)
        for (int64_t t = 0; t < d; ++t)
            local_sum += local_x[i*d + t];
    MPI_Reduce(&local_sum, &total_sum, 1, MPI_DOUBLE, MPI_SUM, 0, MPI_COMM_WORLD);

    int valid = 1;
    if (rank == 0) {
        int64_t expected = 0;
        printf("n=%" PRId64 ", d=%" PRId64 ", processes=%d\n", n, d, p);
        for (int r = 0; r < p; ++r) {
            int64_t first = ranges[2*r], count = ranges[2*r+1];
            if (first != expected || count < 0 || count > n - expected) valid = 0;
            expected += count;
            printf("rank %d: [ %" PRId64 ", %" PRId64 " ) count=%" PRId64 "\n",
                   r, first, first + count, count);
        }
        if (expected != n) valid = 0;
        printf("Coverage: %s; coordinate sum=%.17g\n", valid ? "PASS" : "FAIL", total_sum);
        if (provided < MPI_THREAD_MULTIPLE)
            puts("Note: MPI_THREAD_MULTIPLE unavailable; this distribution demo needs no concurrent MPI calls.");
    }
    MPI_Bcast(&valid, 1, MPI_INT, 0, MPI_COMM_WORLD);
    free(ranges);
    free(local_x);
    MPI_Finalize();
    return valid ? 0 : 1;
}
