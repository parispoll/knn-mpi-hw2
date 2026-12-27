#!/bin/bash -l
#SBATCH --job-name=knn-check-sift-recovery
#SBATCH --partition=batch
#SBATCH --ntasks=1
#SBATCH --cpus-per-task=1
#SBATCH --mem=2G
#SBATCH --time=00:20:00
#SBATCH --output=knn-check-sift-recovery-%j.out
set -euo pipefail
cd /home/p/paripoll/knn-hw2-run
module load gcc/14.2.0 python/3.12.5
export OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1
second="${1:?Part 2 job ID}"
third="${2:?Part 3 job ID}"
joined="/scratch/p/paripoll/knn-hw2/sift-recovery-${SLURM_JOB_ID}"
mkdir "$joined"
ln -s /scratch/p/paripoll/knn-hw2/2829330/part-1.mat "$joined/part-1.mat"
ln -s "/scratch/p/paripoll/knn-hw2/$second/part-2-rep1.mat" "$joined/part-2.mat"
ln -s "/scratch/p/paripoll/knn-hw2/$third/part-3-rep1.mat" "$joined/part-3.mat"
.venv-check/bin/python tests/validate_large_outputs.py sift1m "$joined"
