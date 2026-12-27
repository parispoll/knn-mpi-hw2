#!/bin/bash -l
#SBATCH --job-name=knn-validate
#SBATCH --partition=batch
#SBATCH --ntasks=1
#SBATCH --cpus-per-task=1
#SBATCH --mem=1G
#SBATCH --time=00:05:00
#SBATCH --output=knn-validate-%j.out
set -euo pipefail
cd "${SLURM_SUBMIT_DIR:?}"
module load python/3.12.5
export OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1
pilot="${1:?Pass results/pilot-JOBID}"
for f in "$pilot"/*.mat; do
    .venv-check/bin/python tests/validate_personal_output.py "$f" 257 64 11209
done
