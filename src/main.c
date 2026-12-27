#include "knn_ring.h"
#include "knn_symmetric.h"
#include "knn_travel.h"
#include "partition.h"
#include "knnio.h"
#include <errno.h>
#include <inttypes.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int64_t number(const char *text, MPI_Comm comm) {
    char *end;
    errno = 0;
    intmax_t v = strtoimax(text, &end, 10);
    if (errno || end == text || *end || v <= 0 || v > INT64_MAX) {
        fprintf(stderr, "Invalid positive integer: %s\n", text);
        MPI_Abort(comm, 1);
    }
    return (int64_t)v;
}

int main(int argc, char **argv) {
    int provided, rank, p;
    MPI_Init_thread(&argc, &argv, MPI_THREAD_MULTIPLE, &provided);
    MPI_Comm comm = MPI_COMM_WORLD;
    MPI_Comm_rank(comm, &rank);
    MPI_Comm_size(comm, &p);
    if (argc != 4 && argc != 6) {
        if (!rank) fprintf(stderr, "usage: knn DATA PART OUTPUT.mat [personal_n personal_d]\n"
            "DATA: personal, mnist, sift1m, gist1m or a MAT path. PART: 1, 2, 3.\n");
        MPI_Abort(comm, 1);
    }
    int64_t part_value = number(argv[2], comm);
    if (part_value > 3) MPI_Abort(comm, 1);
    int part = (int)part_value;
    const char *progress = getenv("MPIR_CVAR_ASYNC_PROGRESS");
    int thread = progress && strcmp(progress, "0") != 0;
    if (thread && provided < MPI_THREAD_MULTIPLE) {
        if (!rank) fprintf(stderr, "Async progress requested without MPI_THREAD_MULTIPLE.\n");
        MPI_Abort(comm, 2);
    }
    int64_t n, d, first, m;
    double *x = NULL;
    if (!strcmp(argv[1], "personal")) {
        n = argc == 6 ? number(argv[4], comm) : 524288;
        d = argc == 6 ? number(argv[5], comm) : 64;
        PointShare s = {0, 0};
        point_share(n, rank, p, &s);
        first = s.first; m = s.count;
        if ((uint64_t)n > SIZE_MAX/sizeof(double)/(uint64_t)d) MPI_Abort(comm, 3);
        if (m) x = personal_share(11209, n, d, first, m);
    } else {
        if (argc != 4) MPI_Abort(comm, 1);
        char path[128];
        const char *file = argv[1];
        if (!strcmp(file,"mnist") || !strcmp(file,"sift1m") || !strcmp(file,"gist1m")) {
            snprintf(path, sizeof path, "/mnt/apps/share/pds-data/%s.mat", file);
            file = path;
        }
        if (read_share(file, rank, p, &n, &d, &first, &m, &x)) MPI_Abort(comm, 3);
    }
    /* Output collection uses legacy MPI int counts; reject overflow explicitly. */
    if (n <= KNN_K || n > INT_MAX/KNN_K || d <= 0 ||
        (uint64_t)n > SIZE_MAX/sizeof(Neighbor)/KNN_K || (m && !x))
        MPI_Abort(comm, 3);
    Neighbor *best = malloc((size_t)(m ? m : 1)*KNN_K*sizeof *best);
    if (!best) MPI_Abort(comm, 3);

    RingStats ring = {0};
    SymmetricStats symmetric = {0};
    MPI_Barrier(comm);
    double start = MPI_Wtime();
    int status;
    if (part == 1) status = knn_ring(x,n,d,KNN_K,best,comm,&ring);
    else if (part == 2) status = knn_symmetric(x,n,d,best,comm,&symmetric);
    else status = knn_travel(x,n,d,best,comm,&symmetric);
    double elapsed = MPI_Wtime()-start, total;
    if (status) MPI_Abort(comm, 4);
    MPI_Reduce(&elapsed,&total,1,MPI_DOUBLE,MPI_MAX,0,comm);
    double local_phases[3] = {part == 1 ? ring.compute_seconds : symmetric.compute_seconds,
        part == 1 ? ring.wait_seconds : symmetric.wait_seconds, symmetric.reduction_seconds};
    double max_phases[3];
    MPI_Reduce(local_phases,max_phases,3,MPI_DOUBLE,MPI_MAX,0,comm);
    uint64_t pairs;
    MPI_Reduce(&symmetric.pairs,&pairs,1,MPI_UINT64_T,MPI_SUM,0,comm);
    if (!rank && part >= 2 && pairs != (uint64_t)n*(n-1)/2) MPI_Abort(comm,5);

    /* Collect only for output, AFTER the measured algorithm. Part 3 itself
     * never allocates n rows. Rank 0 needs full arrays for starter/write_knn. */
    int64_t *idx = malloc((size_t)(m ? m : 1)*KNN_K*sizeof *idx);
    double *dist = malloc((size_t)(m ? m : 1)*KNN_K*sizeof *dist);
    int *counts = malloc((size_t)p*sizeof *counts), *offsets = malloc((size_t)p*sizeof *offsets);
    int64_t *all_idx = rank == 0 ? malloc((size_t)n*KNN_K*sizeof *all_idx) : NULL;
    double *all_dist = rank == 0 ? malloc((size_t)n*KNN_K*sizeof *all_dist) : NULL;
    if (!idx || !dist || !counts || !offsets || (!rank && (!all_idx || !all_dist))) MPI_Abort(comm,3);
    for (int64_t i = 0; i < m; ++i) for (int j = 0; j < KNN_K; ++j) {
        Neighbor v = best[i*KNN_K+j];
        if (v.index < 0 || v.index >= n || v.index == first+i || !isfinite(v.distance2) || v.distance2 < 0)
            MPI_Abort(comm,5);
        idx[i*KNN_K+j] = v.index;
        dist[i*KNN_K+j] = sqrt(v.distance2);
    }
    for (int r = 0; r < p; ++r) {
        PointShare s = {0, 0};
        point_share(n,r,p,&s);
        counts[r] = (int)(s.count*KNN_K); offsets[r] = (int)(s.first*KNN_K);
    }
    MPI_Gatherv(idx,counts[rank],MPI_INT64_T,all_idx,counts,offsets,MPI_INT64_T,0,comm);
    MPI_Gatherv(dist,counts[rank],MPI_DOUBLE,all_dist,counts,offsets,MPI_DOUBLE,0,comm);
    int output_error = 0;
    if (!rank) {
        output_error = write_knn(argv[3],n,KNN_K,all_idx,all_dist);
        const char *job = getenv("SLURM_JOB_ID"), *step = getenv("SLURM_STEP_ID");
        printf("CSV,%s,%s,%s,%d,%d,%d,%.9f,%.9f,%.9f,%.9f\n",
            job ? job : "local",step ? step : "local",argc == 6 ? "personal-small" : argv[1],part,p,thread,total,
            max_phases[0],max_phases[1],max_phases[2]);
        printf("OUTPUT %s: %s; n=%" PRId64 " d=%" PRId64 "\n",argv[3],output_error ? "FAIL" : "OK",n,d);
    }
    MPI_Bcast(&output_error,1,MPI_INT,0,comm);
    free(x); free(best); free(idx); free(dist); free(counts); free(offsets); free(all_idx); free(all_dist);
    MPI_Finalize();
    return output_error ? 1 : 0;
}
