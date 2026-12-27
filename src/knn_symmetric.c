#include "knn_symmetric.h"
#include "knn_travel.h"
#include "partition.h"
#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static void check(int status, MPI_Comm comm) {
    if (status != MPI_SUCCESS) MPI_Abort(comm, status);
}

/* len counts whole rows, not individual Neighbor entries. No MPI calls here. */
static void merge_operation(void *input, void *inout, int *len, MPI_Datatype *type) {
    (void)type;
    const KnnRow *a = input;
    KnnRow *b = inout;
    for (int i = 0; i < *len; ++i) knn_merge_rows(a + i, b + i, b + i);
}

int knn_symmetric(const double *local_x, int64_t n, int64_t d,
                  Neighbor *local_best, MPI_Comm comm, SymmetricStats *stats) {
    int rank, p;
    check(MPI_Comm_rank(comm, &rank), comm);
    check(MPI_Comm_size(comm, &p), comm);
    PointShare own = {0, 0};
    int invalid = point_share(n, rank, p, &own) != 0 || n <= KNN_K || n > INT_MAX || d <= 0;
    int64_t capacity = n > 0 ? n/p + (n%p != 0) : 0;
    if (!invalid) invalid = capacity > INT_MAX/d ||
        (uint64_t)capacity > SIZE_MAX/sizeof(double)/(uint64_t)d ||
        (uint64_t)n > SIZE_MAX/sizeof(KnnRow) ||
        (own.count && (!local_x || !local_best));
    int any_invalid;
    check(MPI_Allreduce(&invalid, &any_invalid, 1, MPI_INT, MPI_MAX, comm), comm);
    if (any_invalid) return -1;

    size_t bytes = (size_t)capacity*(size_t)d*sizeof(double);
    double *current = malloc(bytes), *incoming = malloc(bytes), *sending = malloc(bytes);
    KnnRow *partial = malloc((size_t)n*sizeof *partial);
    KnnRow *final = malloc((size_t)(own.count ? own.count : 1)*sizeof *final);
    int *counts = malloc((size_t)p*sizeof *counts);
    if (!current || !incoming || !sending || !partial || !final || !counts)
        MPI_Abort(comm, 3);
    for (int64_t i = 0; i < n; ++i) neighbors_init(partial[i].best, KNN_K);
    for (int r = 0; r < p; ++r) {
        PointShare s = {0, 0};
        point_share(n, r, p, &s);
        counts[r] = (int)s.count;
    }
    if (own.count) memcpy(current, local_x, (size_t)own.count*(size_t)d*sizeof(double));
    int next = (rank+1)%p, previous = rank == 0 ? p-1 : rank-1, owner = rank;
    SymmetricStats timing = {0};
    for (int step = 0; step < p; ++step) {
        PointShare block = {0, 0};
        point_share(n, owner, p, &block);
        int exchange = step+1 < p;
        int arriving_owner = owner == 0 ? p-1 : owner-1;
        MPI_Request requests[2]; MPI_Status statuses[2];
        if (exchange) {
            PointShare arriving = {0, 0};
            point_share(n, arriving_owner, p, &arriving);
            size_t send_bytes = (size_t)block.count*(size_t)d*sizeof(double);
            if (send_bytes) memcpy(sending, current, send_bytes);
            check(MPI_Irecv(incoming, (int)(arriving.count*d), MPI_DOUBLE,
                            previous, 420, comm, &requests[0]), comm);
            check(MPI_Isend(sending, (int)(block.count*d), MPI_DOUBLE,
                            next, 420, comm, &requests[1]), comm);
        }
        double start = MPI_Wtime();
        for (int64_t i = 0; i < own.count; ++i) {
            int64_t a = own.first+i;
            for (int64_t j = 0; j < block.count; ++j) {
                int64_t b = block.first+j;
                if (a >= b) continue; /* Exactly one orientation of each pair. */
                double distance2 = squared_distance(local_x+i*d, current+j*d, (size_t)d);
                neighbors_offer(partial[a].best, KNN_K, b, distance2);
                neighbors_offer(partial[b].best, KNN_K, a, distance2);
                ++timing.pairs;
            }
        }
        timing.compute_seconds += MPI_Wtime()-start;
        if (exchange) {
            start = MPI_Wtime();
            check(MPI_Waitall(2, requests, statuses), comm);
            timing.wait_seconds += MPI_Wtime()-start;
            double *swap = current; current = incoming; incoming = swap;
            owner = arriving_owner;
        }
    }

    MPI_Datatype row = knn_row_type(comm);
    MPI_Op merge;
    check(MPI_Op_create(merge_operation, 1, &merge), comm);
    double start = MPI_Wtime();
    /* Reduce all partial rows, then leave each rank only its own final rows. */
    check(MPI_Reduce_scatter(partial, final, counts, row, merge, comm), comm);
    timing.reduction_seconds = MPI_Wtime()-start;
    for (int64_t i = 0; i < own.count; ++i)
        memcpy(local_best+i*KNN_K, final[i].best, sizeof final[i].best);
    check(MPI_Op_free(&merge), comm);
    check(MPI_Type_free(&row), comm);
    free(partial); free(final); free(counts);
    free(current); free(incoming); free(sending);
    if (stats) *stats = timing;
    return 0;
}
