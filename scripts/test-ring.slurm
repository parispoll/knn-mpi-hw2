#!/bin/bash -l
#SBATCH --job-name=knn-ring-test
#SBATCH --partition=batch
#SBATCH --ntasks=4
#SBATCH --cpus-per-task=1
#SBATCH --mem-per-cpu=256M
#SBATCH --time=00:03:00
#SBATCH --output=knn-ring-test-%j.out
set -euo pipefail
cd "${SLURM_SUBMIT_DIR:?Submit from repository root}"
source /mnt/apps/share/pds-data/sw/env.sh
export MPIR_CVAR_ASYNC_PROGRESS=0
make test_ring_mpi
for p in 1 2 3 4; do
    srun --ntasks="$p" --cpus-per-task=1 ./test_ring_mpi 17 2 10
    srun --ntasks="$p" --cpus-per-task=1 ./test_ring_mpi 17 2 10 2
    srun --ntasks="$p" --cpus-per-task=1 ./test_ring_mpi 17 2 10 3
done
srun --ntasks=4 --cpus-per-task=1 ./test_ring_mpi 3 2 2
srun --ntasks=4 --cpus-per-task=1 ./test_ring_mpi 31 64 10
srun --ntasks=4 --cpus-per-task=1 ./test_ring_mpi 31 64 10 2
srun --ntasks=4 --cpus-per-task=1 ./test_ring_mpi 31 64 10 3
