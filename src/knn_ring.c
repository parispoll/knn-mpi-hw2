#include "knn_ring.h"
#include "partition.h"
#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static void mpi_check(int status, MPI_Comm comm) {
    if (status != MPI_SUCCESS) MPI_Abort(comm, status);
}

int knn_ring(const double *local_x, int64_t n, int64_t d, int k,
             Neighbor *local_best, MPI_Comm comm, RingStats *stats) {
    int rank, p;
    mpi_check(MPI_Comm_rank(comm, &rank), comm);
    mpi_check(MPI_Comm_size(comm, &p), comm);
    PointShare own = {0, 0};
    int invalid = point_share(n, rank, p, &own) != 0 || n < 2 || d <= 0 || k <= 0 || k >= n;
    int64_t capacity = n > 0 ? n / p + (n % p != 0) : 0;
    if (!invalid) {
        invalid = capacity > INT_MAX / d ||
                  (uint64_t)capacity > SIZE_MAX / sizeof(double) / (uint64_t)d ||
                  (uint64_t)own.count > SIZE_MAX / sizeof(Neighbor) / (unsigned)k ||
                  (own.count && (!local_x || !local_best));
    }
    int any_invalid;
    mpi_check(MPI_Allreduce(&invalid, &any_invalid, 1, MPI_INT, MPI_MAX, comm), comm);
    if (any_invalid) return -1;

    size_t bytes = (size_t)capacity * (size_t)d * sizeof(double);
    double *current = malloc(bytes), *incoming = malloc(bytes), *sending = malloc(bytes);
    if (!current || !incoming || !sending) MPI_Abort(comm, 3);
    if (own.count) memcpy(current, local_x, (size_t)own.count * (size_t)d * sizeof(double));
    for (int64_t i = 0; i < own.count; ++i)
        neighbors_init(local_best + i*k, (size_t)k);

    int next = (rank + 1) % p;
    int previous = rank == 0 ? p - 1 : rank - 1;
    int owner = rank;
    double compute_seconds = 0.0, wait_seconds = 0.0;
    for (int step = 0; step < p; ++step) {
        PointShare block = {0, 0};
        point_share(n, owner, p, &block);
        int exchange = step + 1 < p;
        MPI_Request requests[2]; MPI_Status statuses[2];
        int incoming_owner = owner == 0 ? p - 1 : owner - 1;
        if (exchange) {
            PointShare arriving = {0, 0};
            point_share(n, incoming_owner, p, &arriving);
            size_t send_bytes = (size_t)block.count * (size_t)d * sizeof(double);
            /* A pending MPI send buffer must not be accessed by computation.
             * Keep a separate send snapshot; current remains safe to read. */
            if (send_bytes) memcpy(sending, current, send_bytes);
            mpi_check(MPI_Irecv(incoming, (int)(arriving.count*d), MPI_DOUBLE,
                                previous, 410, comm, &requests[0]), comm);
            mpi_check(MPI_Isend(sending, (int)(block.count*d), MPI_DOUBLE,
                                next, 410, comm, &requests[1]), comm);
        }

        double start = MPI_Wtime();
        for (int64_t i = 0; i < own.count; ++i) {
            int64_t target = own.first + i;
            for (int64_t j = 0; j < block.count; ++j) {
                int64_t candidate = block.first + j;
                if (target == candidate) continue;
                double distance2 = squared_distance(local_x + i*d, current + j*d, (size_t)d);
                neighbors_offer(local_best + i*k, (size_t)k, candidate, distance2);
            }
        }
        compute_seconds += MPI_Wtime() - start;

        if (exchange) {
            start = MPI_Wtime();
            mpi_check(MPI_Waitall(2, requests, statuses), comm);
            wait_seconds += MPI_Wtime() - start;
            double *swap = current;
            current = incoming;
            incoming = swap;
            owner = incoming_owner;
        }
    }
    free(current);
    free(incoming);
    free(sending);
    if (stats) *stats = (RingStats){compute_seconds, wait_seconds};
    return 0;
}
