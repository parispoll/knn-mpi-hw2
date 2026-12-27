#ifndef KNN_PARTITION_H
#define KNN_PARTITION_H
#include <stdint.h>

typedef struct {
    int64_t first; /* Global index of the first local point. */
    int64_t count;
} PointShare;

/* Same intervals as starter/read_share: [n*rank/p, n*(rank+1)/p).
 * Avoids overflowing the product n*rank. Empty shares are allowed. */
static inline int point_share(int64_t n, int rank, int p, PointShare *share) {
    if (!share || n < 0 || p <= 0 || rank < 0 || rank >= p) return -1;
    int64_t q = n / p, r = n % p;
    int64_t begin = q * rank + r * rank / p;
    int64_t end = q * (rank + 1LL) + r * (rank + 1LL) / p;
    share->first = begin;
    share->count = end - begin;
    return 0;
}
#endif
