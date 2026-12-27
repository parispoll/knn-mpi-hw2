#!/bin/bash -l
#SBATCH --job-name=knn-serial-test
#SBATCH --partition=batch
#SBATCH --ntasks=1
#SBATCH --cpus-per-task=1
#SBATCH --mem=256M
#SBATCH --time=00:02:00
#SBATCH --output=knn-serial-test-%j.out

set -euo pipefail
# Submit from the repository root with: sbatch scripts/test-serial.slurm
cd "${SLURM_SUBMIT_DIR:?Submit this script with sbatch}"
source /mnt/apps/share/pds-data/sw/env.sh
make test_serial
srun --ntasks=1 --cpus-per-task=1 ./test_serial
