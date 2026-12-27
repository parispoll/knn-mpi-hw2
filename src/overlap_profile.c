/* Isolated references for Part 1. This is a measurement tool, not Part 4.
 * compute: the SAME scalar top-k kernel, with blocking exchange between
 * timed compute phases; no MPI request is pending during those phases.
 * comm: the SAME p-1 coordinate shifts and send snapshots, without top-k.
 * Profile times go to overlap.csv, NOT to the full-search times.csv.
 */
#include "knn_serial.h"
#include "partition.h"
#include "knnio.h"
#include <mpi.h>
#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check(int status) {
    if (status != MPI_SUCCESS) MPI_Abort(MPI_COMM_WORLD, status);
}

int main(int argc, char **argv) {
    int rank, p, provided;
    MPI_Init_thread(&argc, &argv, MPI_THREAD_MULTIPLE, &provided);
    MPI_Comm comm = MPI_COMM_WORLD;
    MPI_Comm_rank(comm, &rank);
    MPI_Comm_size(comm, &p);
    if ((argc != 2 && argc != 4) ||
        (strcmp(argv[1], "compute") && strcmp(argv[1], "comm"))) {
        if (!rank) fprintf(stderr, "usage: overlap_profile compute|comm [n d]\n");
        MPI_Abort(comm, 1);
    }
    int compute = !strcmp(argv[1], "compute");
    const char *progress = getenv("MPIR_CVAR_ASYNC_PROGRESS");
    int thread = progress && strcmp(progress, "0");
    if ((compute && thread) || (thread && provided < MPI_THREAD_MULTIPLE)) {
        if (!rank) fprintf(stderr, "Compute-only needs progress off; progress on needs MULTIPLE.\n");
        MPI_Abort(comm, 1);
    }
    int64_t n = argc == 4 ? strtoll(argv[2], NULL, 10) : 524288;
    int64_t d = argc == 4 ? strtoll(argv[3], NULL, 10) : 64;
    PointShare own = {0, 0};
    if (point_share(n, rank, p, &own) || n <= 10 || d <= 0 ||
        n/p+(n%p != 0) > INT_MAX/d ||
        (uint64_t)n > SIZE_MAX/sizeof(double)/(uint64_t)d ||
        (uint64_t)n > SIZE_MAX/10/sizeof(Neighbor)) MPI_Abort(comm, 1);
    int64_t capacity = n/p+(n%p != 0);
    size_t bytes = (size_t)capacity*(size_t)d*sizeof(double);
    double *x = own.count ? personal_share(11209,n,d,own.first,own.count) : NULL;
    double *current = malloc(bytes), *incoming = malloc(bytes), *sending = malloc(bytes);
    Neighbor *best = compute ? malloc((size_t)(own.count ? own.count : 1)*10*sizeof *best) : NULL;
    if ((own.count && !x) || !current || !incoming || !sending || (compute && !best)) MPI_Abort(comm,3);
    if (own.count) memcpy(current,x,(size_t)own.count*(size_t)d*sizeof(double));
    if (compute) for (int64_t i=0; i<own.count; ++i) neighbors_init(best+i*10,10);
    int next=(rank+1)%p, previous=(rank+p-1)%p, owner=rank;
    double compute_seconds=0.0;
    check(MPI_Barrier(comm));
    double begin = MPI_Wtime();
    for (int step=0; step<p; ++step) {
        PointShare block = {0, 0};
        point_share(n,owner,p,&block);
        if (compute) {
            double start = MPI_Wtime();
            for (int64_t i=0; i<own.count; ++i) {
                for (int64_t j=0; j<block.count; ++j) {
                    int64_t candidate=block.first+j;
                    if (own.first+i == candidate) continue;
                    double squared=squared_distance(x+i*d,current+j*d,(size_t)d);
                    neighbors_offer(best+i*10,10,candidate,squared);
                }
            }
            compute_seconds += MPI_Wtime()-start;
        }
        if (step+1 < p) {
            int incoming_owner=(owner+p-1)%p;
            PointShare arriving = {0, 0};
            point_share(n,incoming_owner,p,&arriving);
            if (compute) {
                MPI_Status status;
                check(MPI_Sendrecv(current,(int)(block.count*d),MPI_DOUBLE,next,450,
                    incoming,(int)(arriving.count*d),MPI_DOUBLE,previous,450,comm,&status));
            } else {
                MPI_Request requests[2]; MPI_Status statuses[2];
                if (block.count) memcpy(sending,current,(size_t)block.count*(size_t)d*sizeof(double));
                check(MPI_Irecv(incoming,(int)(arriving.count*d),MPI_DOUBLE,previous,450,comm,&requests[0]));
                check(MPI_Isend(sending,(int)(block.count*d),MPI_DOUBLE,next,450,comm,&requests[1]));
                check(MPI_Waitall(2,requests,statuses));
            }
            double *swap=current; current=incoming; incoming=swap;
            owner=incoming_owner;
        }
    }
    double local = compute ? compute_seconds : MPI_Wtime()-begin, seconds;
    check(MPI_Reduce(&local,&seconds,1,MPI_DOUBLE,MPI_MAX,0,comm));
    if (compute && n <= 257) {
        /* Verify isolated computation produces actual all-kNN answers. */
        double *full=personal_share(11209,n,d,0,n);
        Neighbor *reference=malloc((size_t)n*10*sizeof *reference);
        if (!full || !reference || knn_serial(full,(size_t)n,(size_t)d,10,reference)) MPI_Abort(comm,3);
        int valid=1, all_valid;
        for (int64_t i=0; i<own.count; ++i) for (int j=0; j<10; ++j) {
            Neighbor a=best[i*10+j], b=reference[(own.first+i)*10+j];
            if (a.index != b.index || a.distance2 != b.distance2) valid=0;
        }
        check(MPI_Allreduce(&valid,&all_valid,1,MPI_INT,MPI_MIN,comm));
        if (!all_valid) MPI_Abort(comm,5);
        if (!rank) puts("PASS isolated compute vs serial");
        free(full); free(reference);
    }
    if (!rank) {
        const char *job=getenv("SLURM_JOB_ID"), *step=getenv("SLURM_STEP_ID");
        printf("PROFILE,%s,%s,%s,%d,%d,%s,%.9f\n",job ? job : "local",
            step ? step : "local",argc == 4 ? "personal-small" : "personal",p,thread,argv[1],seconds);
    }
    free(x); free(current); free(incoming); free(sending); free(best);
    MPI_Finalize();
    return 0;
}
