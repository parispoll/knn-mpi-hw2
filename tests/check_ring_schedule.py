"""Check the ring schedule mathematically; does not execute the C/MPI code."""
cases = 0
for n in range(2, 65):
    for p in range(1, 17):
        blocks = [list(range(n*r//p, n*(r+1)//p)) for r in range(p)]
        owners = list(range(p))
        seen = [[] for _ in range(p)]
        for step in range(p):
            for rank in range(p):
                assert owners[rank] == (rank-step) % p
                seen[rank].extend(blocks[owners[rank]])
            # Each rank receives the previous rank's current block.
            owners = [owners[(rank-1) % p] for rank in range(p)]
        for points in seen:
            assert sorted(points) == list(range(n))
        cases += 1
print(f'PASS: {cases} ring schedules; every rank sees every point exactly once.')
print('This validates the schedule model only; real MPI tests remain pending.')
