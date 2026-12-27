#!/bin/bash -l
#SBATCH --job-name=knn-check-gist
#SBATCH --partition=batch
#SBATCH --ntasks=1
#SBATCH --cpus-per-task=1
#SBATCH --mem=3G
#SBATCH --time=00:20:00
#SBATCH --output=knn-check-gist-%j.out
set -euo pipefail
cd /home/p/paripoll/knn-hw2-run
module load gcc/14.2.0 python/3.12.5
export OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1
.venv-check/bin/python tests/validate_large_outputs.py gist1m "/scratch/p/paripoll/knn-hw2/${1:?GIST job ID}"
.venv-check/bin/python scripts/gather_measurements.py
echo GIST_VALIDATED_AND_COLLECTED
