"""Validate SMALL personal output independently. Requires numpy and h5py.
Usage: python tests/validate_personal_output.py FILE.mat N D [AEM]
Not intended for the full 524288-point dataset (quadratic reference).
"""
import sys
import h5py
import numpy as np

def mix(x):
    mask = (1 << 64)-1
    x = (x + 0x9E3779B97F4A7C15) & mask
    x = ((x ^ (x >> 30))*0xBF58476D1CE4E5B9) & mask
    x = ((x ^ (x >> 27))*0x94D049BB133111EB) & mask
    return x ^ (x >> 31)

def validate(path, n, d, aem):
    if not 10 < n <= 4096 or not 1 <= d <= 1024:
        raise ValueError('Reference checker limited to 11..4096 points and 1..1024 dimensions')
    key = mix(aem)
    x = np.array([[(mix((key+i*d+j) & ((1<<64)-1)) >> 11)*2.0**-53
                   for j in range(d)] for i in range(n)])
    with h5py.File(path) as f:
        # MATLAB v7.3 reverses HDF5 axis order: n-by-10 becomes 10-by-n.
        idx = np.array(f['idx']).T
        dist = np.array(f['dist']).T
    if idx.shape != (n,10) or dist.shape != (n,10):
        raise AssertionError('Expected n-by-10 matrices')
    if not np.all(np.isfinite(idx)) or not np.all(idx == np.floor(idx)):
        raise AssertionError('Indices must be finite integers')
    idx = idx.astype(np.int64)-1
    if np.any(idx < 0) or np.any(idx >= n):
        raise AssertionError('Indices must be MATLAB 1-based and in range')
    for i in range(n):
        if i in idx[i] or len(set(idx[i])) != 10:
            raise AssertionError(f'Invalid/self/duplicate neighbor in row {i}')
        squared = np.sum((x-x[i])**2, axis=1)
        squared[i] = np.inf
        selected = np.sqrt(squared[idx[i]])
        if not np.allclose(dist[i], selected, rtol=1e-12, atol=1e-12):
            raise AssertionError(f'Wrong distance in row {i}')
        if np.any(np.diff(dist[i]) < -1e-12):
            raise AssertionError(f'Unsorted row {i}')
        # Compare distances, allowing any selection among tied neighbors.
        expected = np.sqrt(np.sort(squared)[:10])
        if not np.allclose(dist[i], expected, rtol=1e-12, atol=1e-12):
            raise AssertionError(f'Not the ten nearest in row {i}')
    print(f'PASS: {path}, {n} points, {d} dimensions; all ten nearest neighbors verified')

if __name__ == '__main__':
    if len(sys.argv) not in (4,5):
        raise SystemExit(__doc__)
    validate(sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), int(sys.argv[4]) if len(sys.argv)==5 else 11209)
