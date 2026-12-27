#!/bin/bash -l
#SBATCH --job-name=knn-finish-recovery
#SBATCH --partition=batch
#SBATCH --ntasks=1
#SBATCH --cpus-per-task=1
#SBATCH --mem=256M
#SBATCH --time=00:03:00
#SBATCH --output=knn-finish-recovery-%j.out
set -euo pipefail
cd /home/p/paripoll/knn-hw2-run
plan=results/recovery-sift-2829330/jobs.csv
grep -q '^2829577,progress-off128,' "$plan"
if grep -q ',overlap,' "$plan"; then echo 'Tail already submitted'; exit 1; fi
chain=2829577
job=$(sbatch --parsable --dependency=afterok:"$chain" scripts/overlap.slurm)
printf '%s,overlap,%s\n' "$job" "$chain" >> "$plan"; chain="$job"
job=$(sbatch --parsable --dependency=afterok:"$chain" --job-name=knn-collect --partition=batch --ntasks=1 --cpus-per-task=1 --mem=256M --time=00:03:00 --output=knn-collect-%j.out --wrap='cd /home/p/paripoll/knn-hw2-run && python3 scripts/gather_measurements.py')
printf '%s,collect,%s\n' "$job" "$chain" >> "$plan"
for old in 2829334 2829335 2829336 2829337 2829338 2829339 2829340 2829341 2829342; do
    state=$(squeue -h -j "$old" -o '%T' 2>/dev/null || true)
    if [[ "$state" == PENDING ]]; then scancel "$old"; fi
done
squeue -u paripoll -o '%.18i %.24j %.12T %.12M %R'
cat "$plan"
echo RECOVERY_SUBMITTED
