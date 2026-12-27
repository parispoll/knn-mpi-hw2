#include "partition.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>

int main(void) {
    for (int64_t n = 0; n <= 200; ++n) {
        for (int p = 1; p <= 32; ++p) {
            int64_t next = 0, min = INT64_MAX, max = 0;
            for (int rank = 0; rank < p; ++rank) {
                PointShare s = {0, 0};
                assert(point_share(n, rank, p, &s) == 0);
                assert(s.first == n * rank / p);
                assert(s.first == next);
                next += s.count;
                if (s.count < min) min = s.count;
                if (s.count > max) max = s.count;
            }
            assert(next == n && max - min <= 1);
        }
    }
    for (int rank = 0; rank < 7; ++rank) {
        PointShare s = {0, 0};
        assert(point_share(INT64_MAX, rank, 7, &s) == 0);
        assert(s.first >= 0 && s.count >= 0 && s.count <= INT64_MAX - s.first);
        if (rank == 6) assert(s.first + s.count == INT64_MAX);
    }
    PointShare s = {0, 0};
    assert(point_share(-1, 0, 4, &s) == -1);
    assert(point_share(17, 4, 4, &s) == -1);
    puts("PASS: partition coverage, balance, empty shares, large n, invalid arguments.");
    return 0;
}
