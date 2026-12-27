#include "knn_serial.h"
#include <math.h>
#include <stdint.h>

double squared_distance(const double *a, const double *b, size_t d) {
    double sum = 0.0;
#ifdef KNN_SIMD
    /* Optional GIST build: vectorize dimensions, retaining double precision.
     * Reduction order can differ; validate against independent references. */
#pragma omp simd reduction(+:sum)
#endif
    for (size_t t = 0; t < d; ++t) {
        double delta = a[t] - b[t];
        sum += delta * delta;
    }
    return sum;
}

void neighbors_init(Neighbor *best, size_t k) {
    for (size_t j = 0; j < k; ++j)
        best[j] = (Neighbor){.index = INT64_MAX, .distance2 = INFINITY};
}

static int nearer(Neighbor a, Neighbor b) {
    return a.distance2 < b.distance2 ||
           (a.distance2 == b.distance2 && a.index < b.index);
}

void neighbors_offer(Neighbor *best, size_t k, int64_t index, double distance2) {
    Neighbor candidate = {.index = index, .distance2 = distance2};
    if (k == 0 || !nearer(candidate, best[k - 1])) return;
    /* Shift larger distances right; the previous worst falls off the end. */
    size_t pos = k - 1;
    while (pos > 0 && nearer(candidate, best[pos - 1])) {
        best[pos] = best[pos - 1];
        --pos;
    }
    best[pos] = candidate;
}

int knn_serial(const double *x, size_t n, size_t d, size_t k, Neighbor *out) {
    if (!x || !out || n < 2 || d == 0 || k == 0 || k >= n ||
        n > INT64_MAX || n > SIZE_MAX / d || n > SIZE_MAX / k)
        return -1;
    for (size_t i = 0; i < n; ++i) {
        Neighbor *best = out + i * k;
        neighbors_init(best, k);
        for (size_t j = 0; j < n; ++j) {
            if (i == j) continue; /* Exclude self by index, not distance. */
            double distance2 = squared_distance(x + i * d, x + j * d, d);
            neighbors_offer(best, k, (int64_t)j, distance2);
        }
    }
    return 0;
}
