#include "knn_symmetric.h"

void knn_merge_rows(const KnnRow *a, const KnnRow *b, KnnRow *out) {
    KnnRow result;
    int i = 0, j = 0;
    for (int t = 0; t < KNN_K; ++t) {
        int take_a = j == KNN_K || (i < KNN_K &&
            (a->best[i].distance2 < b->best[j].distance2 ||
             (a->best[i].distance2 == b->best[j].distance2 &&
              a->best[i].index <= b->best[j].index)));
        result.best[t] = take_a ? a->best[i++] : b->best[j++];
    }
    *out = result; /* Safe even when out aliases a or b. */
}
