"""Independent Part 3 model. Does not execute C/MPI or measure overlap."""
from math import comb

def best(candidates):
    return sorted(candidates)[:10]

cases = 0
for n in (11, 17, 31):
    for d in (2, 64):
        def point(i):
            i = 0 if i == 1 else i
            return [(i*17 + t*13 + i*t) % 97 for t in range(d)]
        x = [point(i) for i in range(n)]
        def distance(a, b):
            return sum((u-v)**2 for u, v in zip(x[a], x[b]))
        reference = [best((distance(a,b), b) for b in range(n) if b != a) for a in range(n)]
        for p in (1, 2, 3, 4, 8, 16, 32):
            shares = [list(range(n*r//p, n*(r+1)//p)) for r in range(p)]
            home = [[[] for _ in share] for share in shares]
            # Packet owns a global range and one list per point in that range.
            packets = [(r, [[] for _ in shares[r]]) for r in range(p)]
            visited_pairs = set()
            for step in range(p):
                for rank in range(p):
                    owner, rows = packets[rank]
                    assert owner == (rank-step) % p
                    for i, a in enumerate(shares[rank]):
                        for j, b in enumerate(shares[owner]):
                            if a >= b:
                                continue
                            assert (a,b) not in visited_pairs
                            visited_pairs.add((a,b))
                            dist = distance(a,b)
                            home[rank][i] = best(home[rank][i] + [(dist,b)])
                            rows[j] = best(rows[j] + [(dist,a)])
                # Lists move only AFTER being updated. Include return-home shift.
                packets = [packets[(rank-1)%p] for rank in range(p)]
            assert len(visited_pairs) == comb(n,2)
            for rank in range(p):
                owner, returned = packets[rank]
                assert owner == rank
                for i, a in enumerate(shares[rank]):
                    result = best(home[rank][i] + returned[i])
                    assert result == reference[a]
                    assert len({neighbor for _,neighbor in result}) == 10
            cases += 1
print(f'PASS: {cases} Part 3 model cases; exact pair count, packet return, unique top-10 and serial agreement.')
print('Includes p=1, empty ranks, uneven shares, coincident points, ties, 2D and 64D.')
print('Actual C/MPI execution and communication overlap remain unverified.')
