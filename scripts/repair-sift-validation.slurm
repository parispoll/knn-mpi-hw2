#!/bin/bash -l
#SBATCH --job-name=knn-repair-validation
#SBATCH --partition=batch
#SBATCH --ntasks=1
#SBATCH --cpus-per-task=1
#SBATCH --mem=256M
#SBATCH --time=00:03:00
#SBATCH --output=knn-repair-validation-%j.out
set -euo pipefail
unset SLURM_MEM_PER_NODE SLURM_MEM_PER_CPU SLURM_MEM_PER_GPU
export SBATCH_EXPORT=ALL SLURM_EXPORT_ENV=ALL
controller_dir="${SLURM_SUBMIT_DIR:?}"
cd /home/p/paripoll/knn-hw2-run
lock=results/repair-sift-validation-2829613
mkdir "$lock" || { echo 'Repair already attempted; inspect its log'; exit 1; }
state=$(squeue -h -j 2829614 -o '%T')
[[ "$state" == PENDING ]] || { echo "Unexpected scaling job state: $state" >&2; exit 1; }
cp "$controller_dir/recovery-validate.slurm" scripts/recovery-validate.slurm
bash -n scripts/recovery-validate.slurm
validator=$(sbatch --export=ALL --parsable scripts/recovery-validate.slurm 2829611 2829612)
printf 'validator=%s\n' "$validator" | tee "$lock/submitted.txt"
# Keep the existing downstream computations, changing only their first dependency.
scontrol update JobId=2829614 Dependency=afterok:"$validator"
scontrol show job 2829614 -o > "$lock/scaling-dependency.txt"
echo VALIDATION_REPAIR_SUBMITTED
