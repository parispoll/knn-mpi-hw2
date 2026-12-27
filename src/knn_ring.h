#ifndef KNN_RING_H
#define KNN_RING_H
#include "knn_serial.h"
#include <mpi.h>

typedef struct {
    double compute_seconds;
    double wait_seconds;
} RingStats;

/* Collective call. Each rank supplies its point_share(n,rank,p) coordinates
 * and space for count*k output neighbors. No global coordinate array is kept.
 * n,d,k must be identical across ranks. All coordinates must be finite.
 * Returns 0 on success; allocation/MPI errors terminate the communicator.
 * Empty ranks may pass NULL for local_x and local_best. */
int knn_ring(const double *local_x, int64_t n, int64_t d, int k,
             Neighbor *local_best, MPI_Comm comm, RingStats *stats);
#endif
