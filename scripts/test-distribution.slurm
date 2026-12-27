#!/bin/bash -l
#SBATCH --job-name=knn-distribution
#SBATCH --partition=batch
#SBATCH --ntasks=4
#SBATCH --cpus-per-task=1
#SBATCH --mem-per-cpu=256M
#SBATCH --time=00:02:00
#SBATCH --output=knn-distribution-%j.out
set -euo pipefail
cd "${SLURM_SUBMIT_DIR:?Submit from repository root}"
source /mnt/apps/share/pds-data/sw/env.sh
make distribute_mpi test_partition
srun --ntasks=1 --cpus-per-task=1 ./test_partition
srun --ntasks=4 --cpus-per-task=1 ./distribute_mpi 17 2
srun --ntasks=4 --cpus-per-task=1 ./distribute_mpi 3 2
