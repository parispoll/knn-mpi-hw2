#!/bin/bash -l
#SBATCH --job-name=knn-check-remaining
#SBATCH --partition=batch
#SBATCH --ntasks=1
#SBATCH --cpus-per-task=1
#SBATCH --mem=3G
#SBATCH --time=00:20:00
#SBATCH --output=knn-check-remaining-%j.out
set -euo pipefail
cd /home/p/paripoll/knn-hw2-run
module load gcc/14.2.0 python/3.12.5
export OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1
joined="/scratch/p/paripoll/knn-hw2/check-remaining-${SLURM_JOB_ID}"
mkdir "$joined"
# Keep one known baseline and every new personal output in the same comparison.
ln -s /scratch/p/paripoll/knn-hw2/2829328/part-3.mat "$joined/part-baseline.mat"
for job in 2829614 2829615 2829616 2829617 2829618 2829619; do
    found=0
    for file in /scratch/p/paripoll/knn-hw2/"$job"/part-*.mat; do
        [[ -f "$file" ]] || continue
        ln -s "$file" "$joined/part-${job}-$(basename "$file")"
        found=$((found+1))
    done
    case "$job" in
        2829614|2829615|2829616) expected=3 ;;
        2829617) expected=4 ;;
        *) expected=1 ;;
    esac
    [[ "$found" == "$expected" ]] || { echo "Wrong output count: $job $found expected $expected"; exit 1; }
done
[[ -f /scratch/p/paripoll/knn-hw2/2829620/both.mat ]]
ln -s /scratch/p/paripoll/knn-hw2/2829620/both.mat "$joined/part-2829620-both.mat"
.venv-check/bin/python tests/validate_large_outputs.py personal "$joined"
echo REMAINING_VALIDATION_COMPLETE
