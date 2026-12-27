"""Independent Python model; does NOT execute or certify C/MPI."""
import math
import random

def point(i, d):
    if i == 1:
        i = 0
    return [(i*17 + t*13 + i*t) % 97 for t in range(d)]

def top10(candidates):
    return sorted(candidates)[:10]

rng = random.Random(11209)
cases = 0
for n in (11, 17, 31):
    for d in (2, 64):
        x = [point(i, d) for i in range(n)]
        def distance(i, j):
            return sum((a-b)**2 for a, b in zip(x[i], x[j]))
        expected = [top10((distance(i, j), j) for j in range(n) if j != i) for i in range(n)]
        for p in (1, 2, 3, 4, 8, 16, 32):
            partial = [[[] for _ in range(n)] for _ in range(p)]
            pairs = set()
            for rank in range(p):
                for step in range(p):
                    owner = (rank-step) % p
                    for a in range(n*rank//p, n*(rank+1)//p):
                        for b in range(n*owner//p, n*(owner+1)//p):
                            if a >= b:
                                continue
                            assert (a, b) not in pairs
                            pairs.add((a, b))
                            dist = distance(a, b)
                            partial[rank][a] = top10(partial[rank][a] + [(dist, b)])
                            partial[rank][b] = top10(partial[rank][b] + [(dist, a)])
            assert len(pairs) == math.comb(n, 2)
            # Merge in different orders and reduction trees.
            for _ in range(3):
                groups = partial.copy()
                rng.shuffle(groups)
                while len(groups) > 1:
                    a, b = groups.pop(), groups.pop()
                    groups.insert(0, [top10(a[i] + b[i]) for i in range(n)])
                assert groups[0] == expected
            cases += 1
print(f'PASS: {cases} model cases; exactly n*(n-1)/2 unique pairs and correct merged top-10.')
print('Includes empty ranks, uneven partitions, equal distances, coincident points and varied reduction trees.')
print('Actual C/MPI execution remains pending.')
