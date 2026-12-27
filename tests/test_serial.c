#include "knn_serial.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static int compare(const void *pa, const void *pb) {
    const Neighbor *a = pa, *b = pb;
    if (a->distance2 != b->distance2)
        return (a->distance2 > b->distance2) - (a->distance2 < b->distance2);
    return (a->index > b->index) - (a->index < b->index);
}

int main(void) {
    const double a[] = {1, 2}, b[] = {4, 6}, c[] = {2, 2};
    assert(squared_distance(a, b, 2) == 25);
    assert(squared_distance(a, c, 2) == 1);
    Neighbor best[3] = {{0, 2}, {1, 5}, {2, 9}};
    neighbors_offer(best, 3, 3, 4);
    neighbors_offer(best, 3, 4, 7);
    assert(best[0].distance2 == 2 && best[1].distance2 == 4 && best[2].distance2 == 5);

    /* Sixteen points, including duplicates and equal-distance neighbors. */
    double x[32];
    for (size_t i = 0; i < 16; ++i) {
        x[2*i] = (double)(i % 4);
        x[2*i+1] = (double)(i / 4);
    }
    x[30] = x[0]; x[31] = x[1];
    Neighbor result[160];
    assert(knn_serial(x, 16, 2, 10, result) == 0);
    for (size_t i = 0; i < 16; ++i) {
        Neighbor reference[15];
        size_t count = 0;
        for (size_t j = 0; j < 16; ++j) {
            if (i == j) continue;
            /* Independent baseline: calculate all distances and sort all. */
            double dx = x[2*i] - x[2*j], dy = x[2*i+1] - x[2*j+1];
            reference[count++] = (Neighbor){(int64_t)j, dx*dx + dy*dy};
        }
        qsort(reference, count, sizeof *reference, compare);
        for (size_t t = 0; t < 10; ++t) {
            assert(result[10*i+t].index == reference[t].index);
            assert(result[10*i+t].distance2 == reference[t].distance2);
        }
    }
    assert(result[0].index == 15 && result[0].distance2 == 0);
    assert(knn_serial(x, 16, 2, 16, result) == -1);
    assert(knn_serial(x, 16, 0, 10, result) == -1);
    puts("PASS: distances, top-k replacement, 16-point reference, ties, duplicate coordinates, self exclusion, invalid dimensions.");
    puts("Point 0: neighbor index, squared distance, distance");
    for (size_t t = 0; t < 10; ++t)
        printf("%lld %.0f %.6f\n", (long long)result[t].index,
               result[t].distance2, sqrt(result[t].distance2));
    return 0;
}
