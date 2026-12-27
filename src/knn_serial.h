#ifndef KNN_SERIAL_H
#define KNN_SERIAL_H
#include <stddef.h>
#include <stdint.h>

/* A row contains k neighbors, sorted by squared distance, then index. */
typedef struct {
    int64_t index;
    double distance2;
} Neighbor;

double squared_distance(const double *a, const double *b, size_t d);
void neighbors_init(Neighbor *best, size_t k);
void neighbors_offer(Neighbor *best, size_t k, int64_t index, double distance2);
/* x holds n points consecutively, d coordinates per point.
 * out has n*k entries. Returns -1 for invalid dimensions or arguments.
 * Coordinates must be finite and squared distances representable in double. */
int knn_serial(const double *x, size_t n, size_t d, size_t k, Neighbor *out);
#endif
