#!/bin/bash -l
#SBATCH --job-name=knn-recover-v3
#SBATCH --partition=batch
#SBATCH --ntasks=1
#SBATCH --cpus-per-task=1
#SBATCH --mem=256M
#SBATCH --time=00:05:00
#SBATCH --output=knn-recover-v3-%j.out
# Small controller job submitted through Job Composer if SSH is unavailable.
# It submits real compute jobs; it never computes nearest neighbors itself.
set -euo pipefail
# Nested sbatch submissions must not inherit the controller's memory request.
unset SLURM_MEM_PER_NODE SLURM_MEM_PER_CPU SLURM_MEM_PER_GPU
export SBATCH_EXPORT=ALL SLURM_EXPORT_ENV=ALL
controller_dir="${SLURM_SUBMIT_DIR:?}"
cd /home/p/paripoll/knn-hw2-run
cp "$controller_dir/recovery-validate.slurm" scripts/recovery-validate.slurm
lock=results/recovery-sift-v3-2829330
mkdir "$lock" || { echo 'Recovery already attempted; inspect its manifest'; exit 1; }
old_jobs=(2829586 2829587 2829588 2829589 2829590 2829591 2829592 2829593 2829594 2829595 2829596)
sacct -j 2829330,2829586,2829587,2829588,2829589,2829590,2829591,2829592,2829593,2829594,2829595,2829596 --format=JobID,State,ExitCode,Elapsed -P > "$lock/accounting-before.txt"
# Do not replace jobs that are already running or have completed.
for old in "${old_jobs[@]}"; do
    state=$(squeue -h -j "$old" -o '%T' 2>/dev/null || true)
    if [[ -n "$state" && "$state" != PENDING ]]; then
        echo "Unexpected state for $old: $state; stopping recovery" >&2; exit 1
    fi
    if [[ -z "$state" ]]; then
        prior=$(sacct -n -X -j "$old" -o State -P | head -n 1)
        if [[ "$prior" == COMPLETED* ]]; then
            echo "Job $old already completed; inspect results before replacing" >&2; exit 1
        fi
    fi
done
bash -n scripts/run-config.slurm
bash -n scripts/recovery-validate.slurm
plan="$lock/jobs.csv"
printf 'job,purpose,dependency\n' > "$plan"
smoke=$(sbatch --export=ALL --parsable scripts/pilot.slurm)
printf '%s,environment-pilot,none\n' "$smoke" >> "$plan"
second=$(sbatch --export=ALL --parsable --dependency=afterok:"$smoke" --time=04:00:00 --ntasks=64 --cpus-per-task=2 --job-name=knn-sift-part2 scripts/run-config.slurm sift1m 2 1 1)
printf '%s,sift-part2,%s\n' "$second" "$smoke" >> "$plan"
third=$(sbatch --export=ALL --parsable --dependency=afterok:"$second" --time=04:00:00 --ntasks=64 --cpus-per-task=2 --job-name=knn-sift-part3 scripts/run-config.slurm sift1m 3 1 1)
printf '%s,sift-part3,%s\n' "$third" "$second" >> "$plan"
chain=$(sbatch --export=ALL --parsable --dependency=afterok:"$third" scripts/recovery-validate.slurm "$second" "$third")
printf '%s,sift-validation,%s\n' "$chain" "$third" >> "$plan"
for p in 8 16 32; do
    case "$p" in 8) limit=06:00:00;; 16) limit=04:00:00;; 32) limit=03:00:00;; esac
    job=$(sbatch --export=ALL --parsable --dependency=afterok:"$chain" --time="$limit" --ntasks="$p" --cpus-per-task=2 --job-name="knn-scale-$p" scripts/run-config.slurm personal all 1 1)
    printf '%s,scaling-%s,%s\n' "$job" "$p" "$chain" >> "$plan"
    chain="$job"
done
job=$(sbatch --export=ALL --parsable --dependency=afterok:"$chain" --ntasks=64 --cpus-per-task=2 --job-name=knn-repeat scripts/run-config.slurm personal 3 1 4)
printf '%s,repetitions,%s\n' "$job" "$chain" >> "$plan"; chain="$job"
job=$(sbatch --export=ALL --parsable --dependency=afterok:"$chain" --time=01:00:00 --ntasks=64 --cpus-per-task=2 --job-name=knn-off64 scripts/run-config.slurm personal 1 0 1)
printf '%s,progress-off64,%s\n' "$job" "$chain" >> "$plan"; chain="$job"
job=$(sbatch --export=ALL --parsable --dependency=afterok:"$chain" --time=01:00:00 --ntasks=128 --cpus-per-task=1 --job-name=knn-off128 scripts/run-config.slurm personal 1 0 1)
printf '%s,progress-off128,%s\n' "$job" "$chain" >> "$plan"; chain="$job"
# The tiny profile test already passed. Do not depend on its old job ID:
# Slurm may have removed it from the live controller's retained job table.
job=$(sbatch --export=ALL --parsable --dependency=afterok:"$chain" scripts/overlap.slurm)
printf '%s,overlap,%s\n' "$job" "$chain" >> "$plan"; chain="$job"
job=$(sbatch --export=ALL --parsable --dependency=afterok:"$chain" --job-name=knn-collect --partition=batch --ntasks=1 --cpus-per-task=1 --mem=256M --time=00:03:00 --output=knn-collect-%j.out --wrap='cd /home/p/paripoll/knn-hw2-run && python3 scripts/gather_measurements.py')
printf '%s,collect,%s\n' "$job" "$chain" >> "$plan"
# Cancel only obsolete PENDING jobs after the replacement chain is submitted.
for old in "${old_jobs[@]}"; do
    state=$(squeue -h -j "$old" -o '%T' 2>/dev/null || true)
    if [[ "$state" == PENDING ]]; then scancel "$old"; fi
done
cat "$plan"
echo RECOVERY_SUBMITTED
