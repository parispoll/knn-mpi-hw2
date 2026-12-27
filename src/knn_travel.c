#include "knn_travel.h"
#include "partition.h"
#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static void check(int status, MPI_Comm comm) {
    if (status != MPI_SUCCESS) MPI_Abort(comm, status);
}

int knn_travel(const double *local_x, int64_t n, int64_t d,
               Neighbor *local_best, MPI_Comm comm, SymmetricStats *stats) {
    int rank, p;
    check(MPI_Comm_rank(comm, &rank), comm);
    check(MPI_Comm_size(comm, &p), comm);
    PointShare own = {0, 0};
    int invalid = point_share(n, rank, p, &own) != 0 || n <= KNN_K || d <= 0;
    int64_t capacity = n > 0 ? n/p + (n%p != 0) : 0;
    if (!invalid) invalid = capacity > INT_MAX/d ||
        (uint64_t)capacity > SIZE_MAX/sizeof(double)/(uint64_t)d ||
        (uint64_t)capacity > SIZE_MAX/sizeof(KnnRow) ||
        (own.count && (!local_x || !local_best));
    int any_invalid;
    check(MPI_Allreduce(&invalid, &any_invalid, 1, MPI_INT, MPI_MAX, comm), comm);
    if (any_invalid) return -1;

    size_t coordinate_bytes = (size_t)capacity*(size_t)d*sizeof(double);
    size_t row_bytes = (size_t)capacity*sizeof(KnnRow);
    double *current_x = malloc(coordinate_bytes), *incoming_x = malloc(coordinate_bytes);
    double *sending_x = malloc(coordinate_bytes);
    KnnRow *current_rows = malloc(row_bytes), *incoming_rows = malloc(row_bytes);
    KnnRow *sending_rows = malloc(row_bytes);
    if (!current_x || !incoming_x || !sending_x ||
        !current_rows || !incoming_rows || !sending_rows) MPI_Abort(comm, 3);
    if (own.count) memcpy(current_x, local_x, (size_t)own.count*(size_t)d*sizeof(double));
    for (int64_t i = 0; i < own.count; ++i) {
        neighbors_init(local_best+i*KNN_K, KNN_K);
        neighbors_init(current_rows[i].best, KNN_K);
    }
    MPI_Datatype row = knn_row_type(comm);
    int next = (rank+1)%p, previous = rank == 0 ? p-1 : rank-1;
    int owner = rank;
    SymmetricStats timing = {0};
    for (int step = 0; step < p; ++step) {
        PointShare block = {0, 0};
        point_share(n, owner, p, &block);
        int arriving_owner = owner == 0 ? p-1 : owner-1;
        MPI_Request requests[4]; MPI_Status statuses[4];
        /* There are p shifts, not p-1: the final one returns lists to owners.
         * For p=1 the original packet is already home, so no exchange is needed. */
        if (p > 1) {
            PointShare arriving = {0, 0};
            point_share(n, arriving_owner, p, &arriving);
            size_t bytes = (size_t)block.count*(size_t)d*sizeof(double);
            if (bytes) memcpy(sending_x, current_x, bytes);
            check(MPI_Irecv(incoming_x, (int)(arriving.count*d), MPI_DOUBLE,
                            previous, 430, comm, &requests[0]), comm);
            check(MPI_Isend(sending_x, (int)(block.count*d), MPI_DOUBLE,
                            next, 430, comm, &requests[1]), comm);
            check(MPI_Irecv(incoming_rows, (int)arriving.count, row,
                            previous, 431, comm, &requests[2]), comm);
        }

        double start = MPI_Wtime();
        for (int64_t i = 0; i < own.count; ++i) {
            int64_t a = own.first+i;
            for (int64_t j = 0; j < block.count; ++j) {
                int64_t b = block.first+j;
                if (a >= b) continue;
                double distance2 = squared_distance(local_x+i*d, current_x+j*d, (size_t)d);
                /* The a-side stays home; the b-side travels with b's packet. */
                neighbors_offer(local_best+i*KNN_K, KNN_K, b, distance2);
                neighbors_offer(current_rows[j].best, KNN_K, a, distance2);
                ++timing.pairs;
            }
        }
        timing.compute_seconds += MPI_Wtime()-start;

        if (p > 1) {
            /* Send rows AFTER updating them. Sending them before computation
             * would forward stale lists and lose the new contributions. */
            size_t bytes = (size_t)block.count*sizeof(KnnRow);
            if (bytes) memcpy(sending_rows, current_rows, bytes);
            check(MPI_Isend(sending_rows, (int)block.count, row,
                            next, 431, comm, &requests[3]), comm);
            start = MPI_Wtime();
            check(MPI_Waitall(4, requests, statuses), comm);
            timing.wait_seconds += MPI_Wtime()-start;
            double *swap_x = current_x; current_x = incoming_x; incoming_x = swap_x;
            KnnRow *swap_rows = current_rows; current_rows = incoming_rows; incoming_rows = swap_rows;
            owner = arriving_owner;
        }
    }
    if (owner != rank) MPI_Abort(comm, 5);
    /* Home rows have neighbors with greater IDs; returned rows have smaller IDs.
     * Merge locally. No n-row array and no final Reduce_scatter are needed. */
    for (int64_t i = 0; i < own.count; ++i) {
        KnnRow home;
        memcpy(home.best, local_best+i*KNN_K, sizeof home.best);
        knn_merge_rows(&home, current_rows+i, &home);
        memcpy(local_best+i*KNN_K, home.best, sizeof home.best);
    }
    check(MPI_Type_free(&row), comm);
    free(current_x); free(incoming_x); free(sending_x);
    free(current_rows); free(incoming_rows); free(sending_rows);
    if (stats) *stats = timing;
    return 0;
}
