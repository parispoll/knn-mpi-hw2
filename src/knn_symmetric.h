#ifndef KNN_SYMMETRIC_H
#define KNN_SYMMETRIC_H
#include "knn_serial.h"
#include <mpi.h>
#define KNN_K 10
typedef struct { Neighbor best[KNN_K]; } KnnRow;
typedef struct {
    double compute_seconds, wait_seconds, reduction_seconds;
    uint64_t pairs;
} SymmetricStats;

/* Merge two sorted partial rows, keeping the best 10 entries. */
void knn_merge_rows(const KnnRow *a, const KnnRow *b, KnnRow *out);

/* Collective Part 2: fixed k=10 as required by the assignment.
 * local_best has point_share(n,rank,p).count rows of 10 neighbors.
 * Each rank keeps n temporary rows, but only its own coordinate share.
 * Inputs n,d must agree across ranks; n must exceed 10. */
int knn_symmetric(const double *local_x, int64_t n, int64_t d,
                  Neighbor *local_best, MPI_Comm comm, SymmetricStats *stats);
#endif
