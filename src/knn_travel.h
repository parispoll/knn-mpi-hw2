#ifndef KNN_TRAVEL_H
#define KNN_TRAVEL_H
#include "knn_symmetric.h"

/* Part 3: k=10; coordinates and partial rows circulate together logically.
 * Each rank keeps only its own share and a constant number of transit buffers.
 * n,d must agree across ranks. Empty ranks may pass NULL local buffers.
 * stats->reduction_seconds is zero: there is no final global row reduction. */
int knn_travel(const double *local_x, int64_t n, int64_t d,
               Neighbor *local_best, MPI_Comm comm, SymmetricStats *stats);

/* Shared MPI datatype for one complete neighbor row. */
MPI_Datatype knn_row_type(MPI_Comm comm);
#endif
