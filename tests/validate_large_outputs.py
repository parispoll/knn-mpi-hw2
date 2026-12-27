"""Full structural/equality checks, exhaustive neighbor reference for sampled rows.
Usage: python tests/validate_large_outputs.py DATA OUTPUT_DIRECTORY
DATA: mnist, sift1m, gist1m, personal. This is a sampled reference, not a
full all-row exhaustive proof. Run through Slurm, outside algorithm timing.
"""
import sys
from pathlib import Path
import h5py
import numpy as np
from validate_personal_output import mix

def mix_array(x):
    x = x + np.uint64(0x9E3779B97F4A7C15)
    x = (x ^ (x >> 30)) * np.uint64(0xBF58476D1CE4E5B9)
    x = (x ^ (x >> 27)) * np.uint64(0x94D049BB133111EB)
    return x ^ (x >> 31)

def personal_block(first, count, d):
    raw = np.arange(first*d, (first+count)*d, dtype=np.uint64)
    raw = mix_array(raw + np.uint64(mix(11209)))
    return ((raw >> 11).astype(np.float64)*2.0**-53).reshape(count,d)

def validate(data, directory):
    paths = sorted(Path(directory).glob('part-*.mat'))
    if not paths:
        raise ValueError('No output files')
    base_idx = base_dist = None
    n = 0
    for path in paths:
        with h5py.File(path) as f:
            idx = np.array(f['idx']).T
            dist = np.array(f['dist']).T
        n = len(idx)
        assert idx.shape == dist.shape == (n,10), 'Wrong dimensions'
        assert np.all(np.isfinite(idx)) and np.all(idx == np.floor(idx)), 'Invalid index'
        idx = idx.astype(np.int64)-1
        assert np.all((idx >= 0) & (idx < n)), 'Index out of range'
        assert np.all(np.isfinite(dist)) and np.all(dist >= 0), 'Invalid distance'
        assert np.all(np.diff(dist,axis=1) >= -1e-12), 'Not sorted'
        assert not np.any(idx == np.arange(n)[:,None]), 'Self neighbor'
        assert not np.any(np.diff(np.sort(idx,axis=1),axis=1) == 0), 'Duplicate neighbor'
        if base_idx is None:
            base_idx, base_dist = idx, dist
        else:
            assert np.array_equal(idx,base_idx), 'Parts disagree on neighbor indices'
            assert np.allclose(dist,base_dist,rtol=1e-12,atol=1e-12), 'Parts disagree on distances'
        print(f'PASS structure/cross-part agreement: {path}',flush=True)
    source = None
    if data == 'personal':
        assert n == 524288
        d = 64
        read = lambda first,count: personal_block(first,count,d)
        # Cross-check vector generator against the scalar independent formula.
        expected = np.array([[(mix((mix(11209)+i*d+j) & ((1<<64)-1)) >> 11)*2.0**-53 for j in range(d)] for i in range(3)])
        assert np.array_equal(read(0,3),expected)
    else:
        source = h5py.File('/mnt/apps/share/pds-data/'+data+'.mat')
        x = source['X']
        assert x.shape[0] == n, 'Unexpected HDF5 input orientation'
        d = x.shape[1]
        read = lambda first,count: np.asarray(x[first:first+count,:])
    samples = np.linspace(0,n-1,8,dtype=np.int64)
    for i in samples:
        y = read(int(i),1)[0]
        squared = np.empty(n)
        for first in range(0,n,4096):
            count = min(4096,n-first)
            delta = read(first,count)-y
            squared[first:first+count] = np.sum(delta*delta,axis=1)
        squared[i] = np.inf
        expected = np.sqrt(np.partition(squared,9)[:10])
        expected.sort()
        assert np.allclose(base_dist[i],expected,rtol=1e-12,atol=1e-12), f'Wrong top10 for sample {i}'
        assert np.allclose(base_dist[i],np.sqrt(squared[base_idx[i]]),rtol=1e-12,atol=1e-12), f'Wrong selected distances {i}'
        print(f'PASS independent exhaustive reference for sampled row {i}',flush=True)
    if source is not None:
        source.close()
    print(f'PASS large validation: {data}, {len(paths)} files, {n} rows; 8 rows independently checked against all candidates',flush=True)

if __name__ == '__main__':
    validate(sys.argv[1],sys.argv[2])
